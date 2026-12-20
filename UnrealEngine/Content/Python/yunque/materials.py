"""Create editable UE graphs, including the 4-UV costume and masked camera transitions."""

from .core import *

MEL = ue.MaterialEditingLibrary
MP = ue.MaterialProperty


class Graph:
    def __init__(self, mat, spec, textures):
        self.mat, self.s, self.tex = mat, spec, textures
        self.cached = {}
        self.layout = 0
        self.uv = None

    def node(self, name, **values):
        self.layout += 1
        expr = MEL.create_material_expression(
            self.mat,
            getattr(ue, "MaterialExpression" + name),
            -2200 + (self.layout // 7) * 310,
            -930 + 245 * (self.layout % 7),
        )
        if not expr:
            raise RuntimeError("Could not create MaterialExpression" + name)
        return props(expr, **values)

    def num(self, n, name=None):
        if name is not None:
            return self.node(
                "ScalarParameter", default_value=float(n), parameter_name=name, group="YunQue"
            )
        key = ("n", float(n))
        if key not in self.cached:
            self.cached[key] = self.node("Constant", r=key[1])
        return self.cached[key]

    def color(self, v, name=None):
        if name:
            return self.node(
                "VectorParameter", default_value=linear(*v), parameter_name=name, group="YunQue"
            )
        return self.node("Constant3Vector", constant=linear(*v))

    @staticmethod
    def socket(a):
        return a if isinstance(a, tuple) else (a, "")

    def link(self, a, to, pin=""):
        a, output = self.socket(a)
        if MEL.connect_material_expressions(a, output, to, pin):
            return
        outs = list(map(str, MEL.get_material_expression_output_names(a)))
        ins = list(map(str, MEL.get_material_expression_input_names(to)))
        actual_in = next((x for x in ins if clean_id(x).casefold() == clean_id(pin).casefold()), pin)
        if len(ins) == 1 or (not pin and ins):
            actual_in = ins[0]
        actual_out = output or (outs[0] if outs else "")
        if MEL.connect_material_expressions(a, actual_out, to, actual_in):
            return
        raise RuntimeError(f"Invalid material connection {output} to {pin} ({outs}, {ins})")

    def out(self, a, prop):
        src, output = self.socket(a)
        key = getattr(MP, "MP_" + prop)
        if not MEL.connect_material_property(src, output, key):
            raise RuntimeError("Cannot connect material property " + prop)

    def two(self, name, a, b):
        n = self.node(name)
        for pin, obj in [("A", a), ("B", b)]:
            self.link(self.num(obj) if isinstance(obj, (float, int)) else obj, n, pin)
        return n

    def mul(self, a, b):
        return self.two("Multiply", a, b)

    def add(self, a, b):
        return self.two("Add", a, b)

    def clamp(self, value):
        node = self.node("Saturate")
        self.link(value, node)
        return node

    def lerp(self, a, b, alpha):
        n = self.node("LinearInterpolate")
        self.link(a, n, "A")
        self.link(b, n, "B")
        self.link(alpha, n, "Alpha")
        return n

    def sample(self, what):
        st = ue.MaterialSamplerType
        sampler = (
            st.SAMPLERTYPE_NORMAL
            if what == "normal"
            else (st.SAMPLERTYPE_MASKS if what in ("orm", "rough_tex", "detail") else st.SAMPLERTYPE_COLOR)
        )
        pic = self.node(
            "TextureSampleParameter2D",
            texture=self.tex[self.s[what]],
            sampler_type=sampler,
            parameter_name=what,
            group="Surface",
        )
        if self.s["type"] not in ("Sky", "Moon"):
            # Blender unwraps carry physical metres. The FBX UV origin is at the opposite edge.
            scale = 1.0 / float(self.s.get("uv", 1.0))
            if self.uv is None:
                tc = self.node("TextureCoordinate", u_tiling=scale, v_tiling=scale)
                if abs(scale - 1) > 1e-5:
                    adjust = self.node("Constant2Vector", r=0.0, g=1.0 - scale)
                    self.uv = self.add(tc, adjust)
                else:
                    self.uv = tc
            self.link(self.uv, pic, "UVs")
        return pic

    def intensity(self, source):
        return self.two("DotProduct", source, self.color((0.2126, 0.7152, 0.0722)))

    def one(self, name, source, pin=""):
        node = self.node(name)
        self.link(source, node, pin)
        return node

    def channel(self, source, channel):
        mask = self.node(
            "ComponentMask", r=channel == 0, g=channel == 1, b=channel == 2, a=channel == 3
        )
        self.link(source, mask)
        return mask

    def costume(self):
        # Six constants per triangle. Extra UVs are constant across each triangle
        # and shared vertices are split at colour boundaries. Symmetric V decoding
        # tolerates either FBX UV convention. RGB are stored in square-root space.
        def decode(layer):
            uv = self.node("TextureCoordinate", coordinate_index=layer)
            u = self.channel(uv, 0)
            v = self.one("Abs", self.add(self.mul(self.channel(uv, 1), 2.0), -1.0))
            return u, v

        r, g = decode(1)
        b, metal = decode(2)
        rough, spec = decode(3)
        srgb = self.two("AppendVector", self.two("AppendVector", r, g), b)
        return self.mul(srgb, srgb), rough, metal, spec

    def eye_mask(self):
        props(
            self.mat,
            blend_mode=ue.BlendMode.BLEND_MASKED,
            dither_opacity_mask=True,
            opacity_mask_clip_value=0.333,
        )
        vis = self.num(1.0, "Visibility")
        # Keep hat, hair and armour in the shadow pass even when the lens is inside them.
        switch = self.node("ShadowReplace")
        pins = [str(n) for n in MEL.get_material_expression_input_names(switch)]
        if len(pins) == 2 and all(pins):
            shadow = next((n for n in pins if "shadow" in n.casefold()), pins[1])
            self.link(vis, switch, pins[0] if pins[1] == shadow else pins[1])
            self.link(self.num(1.0), switch, shadow)
            self.out(switch, "OPACITY_MASK")
        else:
            self.out(vis, "OPACITY_MASK")
            if not STATE["diagnostics"].get("basic_mask"):
                warn("Shadow pass uses the same coverage as the viewing camera on this engine.")
            STATE["diagnostics"]["basic_mask"] = True

    def sea_mask(self):
        # The foreground guardian is much closer than the spherical cloud atlas.
        # A world-height mask lets its tail submerge even if viewed over the rail.
        props(self.mat, blend_mode=ue.BlendMode.BLEND_MASKED, dither_opacity_mask=True)
        world = self.node("WorldPosition")
        x, y, z = (self.channel(world, i) for i in range(3))
        a = self.one("Sine", self.mul(x, 1.0 / 2671.0))
        b = self.one("Sine", self.mul(y, 1.0 / 1603.0))
        wave = self.add(self.mul(a, 330.0), self.mul(b, 166.0))
        t = self.clamp(self.mul(self.add(self.add(z, wave), 2780.0), 1.0 / 2370.0))
        soft = self.mul(self.mul(t, t), self.add(3.0, self.mul(t, -2.0)))
        self.out(soft, "OPACITY_MASK")

    def sun_path(self, roughness):
        # Lumen owns the geometry and sky reflections. A broad, low-energy solar
        # aureole gives the wet stone a little extra gold only when looking west.
        rv = self.node("ReflectionVectorWS")
        direction = self.color((-0.31968, -0.94175, 0.104528))
        angle = self.clamp(self.two("DotProduct", rv, direction))
        hot = self.node("Power", const_exponent=53.0)
        self.link(angle, hot, "Base")
        sheen = self.one("OneMinus", self.clamp(self.mul(roughness, 2.25)))
        glow = self.mul(self.mul(hot, sheen), self.num(0.164, "Solar scatter"))
        return self.mul(glow, self.color((1.0, 0.551, 0.187)))

    def sky(self):
        s = self.s
        moon = s["type"] == "Moon"
        transparent = bool(s.get("alpha") or moon)
        props(
            self.mat,
            shading_model=ue.MaterialShadingModel.MSM_UNLIT,
            two_sided=not moon,
            blend_mode=ue.BlendMode.BLEND_TRANSLUCENT if transparent else ue.BlendMode.BLEND_OPAQUE,
        )
        if not transparent:
            props(self.mat, is_sky=True)
        else:
            optional(self.mat, "cast_ray_traced_shadows", False)
            props(self.mat, translucency_pass=ue.MaterialTranslucencyPass.MTP_BEFORE_DOF)
        raw = self.sample("texture")
        if moon:
            z = self.node("ComponentMask", r=False, g=False, b=True, a=False)
            self.link(self.node("WorldPosition"), z)
            height = self.clamp(self.add(self.mul(z, 1.0 / 181000.0), -0.025))
            tint = self.lerp(self.color((0.785, 0.556, 0.223)), self.color((0.618, 0.491, 0.336)), height)
            angle = self.two("DotProduct", self.node("PixelNormalWS"), self.node("CameraVectorWS"))
            rim = self.clamp(self.add(self.mul(angle, 0.62), 0.43))
            k = self.add(self.mul(self.intensity(raw), 1.064), -0.376)
            base = self.add(tint, self.mul(self.mul(k, rim), self.color((0.957, 0.893, 0.74))))
            haze = self.num(0.0, "Passing mist")
            props(haze, use_custom_primitive_data=True, primitive_data_index=0)
            transmission = self.node("OneMinus")
            self.link(haze, transmission)
            self.out(self.mul(self.add(self.mul(height, 0.376), 0.416), transmission), "OPACITY")
        else:
            tint = (
                (1.0, 0.943, 0.864)
                if not transparent
                else ((0.659, 0.634, 0.607) if not s.get("local") else (1.0, 1.0, 1.0))
            )
            base = self.mul(raw, self.color(tint, "Scattering tint"))
            if transparent:
                self.out((raw, "A"), "OPACITY")
        # Expand luminance selectively to retain the hot cloud edges through the film curve.
        image = self.mul(base, self.add(0.86, self.mul(base, 0.873)))
        self.out(self.mul(image, self.num(0.965, "Sky gain")), "EMISSIVE_COLOR")

    def lit(self):
        s = self.s
        props(self.mat, two_sided=True)
        hero = s.get("part") in ("Head", "Torso", "Body")
        if hero:
            self.eye_mask()
        elif s.get("part") == "Guardian":
            self.sea_mask()
        if s["type"] == "Unlit":
            props(self.mat, shading_model=ue.MaterialShadingModel.MSM_UNLIT)
            self.out(
                self.mul(self.color(s["emission"]), self.num(s["intensity"], "Intensity")),
                "EMISSIVE_COLOR",
            )
            return
        color = self.color(s.get("color", (1.0, 1.0, 1.0)), "Tint")
        light = None
        rough = self.num(s.get("roughness", 0.51), "Roughness")
        metallic = self.num(s.get("metallic", 0.0), "Metallic")
        specular = self.num(s.get("specular", 0.5), "Specular")
        if s.get("packed"):
            dye, grain, metal, shine = self.costume()
            color = self.mul(color, dye)
            rough = self.mul(rough, grain)
            metallic = self.mul(metallic, metal)
            specular = self.mul(specular, shine)
        if "detail" in s:
            thread = self.sample("detail")
            fabric = s["fabric"]
            gain, offset = (1.516, 0.210) if fabric else (1.337, 0.339)
            color = self.mul(color, self.add(self.mul((thread, "R"), gain), offset))
            rough = self.clamp(self.add(rough, self.mul(self.add((thread, "G"), -0.5), 0.466)))
            if fabric:
                color = self.lerp(
                    color, self.color((0.091, 0.062, 0.056)), self.mul((thread, "B"), 0.129)
                )
        if "pattern" in s:
            pct = self.intensity(self.sample("pattern"))
            fac = self.add(self.mul(pct, s.get("pattern_gain", 1.0)), s.get("pattern_bias", 0.0))
            color = self.mul(color, fac)
        if "enamel" in s:
            uv = self.node("TextureCoordinate")
            v = self.node("ComponentMask", r=False, g=True, b=False, a=False)
            self.link(uv, v)
            t = self.clamp(self.add(self.mul(v, -1.873), 1.804))
            color = self.lerp(self.color(s["enamel"]), color, t)
        if "albedo" in s:
            pic = self.sample("albedo")
            color = self.mul(color, pic)
            if "orm" in s:
                color = self.mul(color, self.color((1.93, 1.78, 1.61)))
                calcium = self.clamp(self.add(self.mul(self.intensity(pic), 1.32), -0.038))
                energy = self.add(self.mul(calcium, s.get("calcium", 0.467)), 0.0086)
                light = self.mul(self.color((0.905, 0.562, 0.337)), energy)
        if "normal" in s:
            normal = self.sample("normal")
            normal = self.lerp(
                self.color((0.0, 0.0, 1.0)),
                normal,
                self.num(s.get("normal_strength", 1.0), "Normal strength"),
            )
            self.out(normal, "NORMAL")
        if "orm" in s:
            packed = self.sample("orm")
            self.out((packed, "R"), "AMBIENT_OCCLUSION")
            rough = self.clamp(self.add(self.mul((packed, "G"), 0.871), 0.014))
            metallic = self.mul((packed, "B"), 0.761)
        elif "rough_tex" in s:
            pic = self.sample("rough_tex")
            grain = self.add(self.mul((pic, "R"), s["rough_gain"]), s["rough_bias"])
            rough = self.clamp(self.add(rough, grain) if s.get("packed") else grain)
        if "orm" in s:
            light = self.add(light, self.sun_path(rough))
        if "emission" in s:
            light = self.mul(self.color(s["emission"]), self.num(s["intensity"], "Glow"))
        if hero:
            # Warm reflected skylight on the actor. It is strongest on the outer
            # silhouette so fine trims and the dark braid read against the doors.
            ndotv = self.clamp(self.one("Abs", self.two(
                "DotProduct", self.node("PixelNormalWS"), self.node("CameraVectorWS")
            )))
            rim = self.one("OneMinus", ndotv)
            edge = self.mul(self.mul(rim, rim), self.num(0.073, "Silhouette"))
            scatter = self.mul(
                self.add(color, 0.012), self.mul(self.add(edge, 0.029), self.color((1.0, 0.655, 0.415)))
            )
            light = self.add(light, scatter) if light is not None else scatter
        if s.get("fog", 0.0) > 0.0 and not hero:
            # Distance wash, in centimetres. The strength is exposed for lighting revisions.
            d = self.node("PixelDepth")
            path = self.two("Max", 0.0, self.add(d, -5200.0))
            density = self.num(-0.00000542 * s["fog"] ** 0.70, "Distance wash")
            clear = self.one("Exponential2", self.mul(path, density))
            haze = self.one("OneMinus", clear)
            air = self.mul(self.color((0.474, 0.236, 0.094)), haze)
            light = self.add(air, self.mul(light, clear)) if light is not None else air
            color = self.mul(color, clear)
        coat = s.get("coat", 0.0)
        if coat > 0.07:
            props(self.mat, shading_model=ue.MaterialShadingModel.MSM_CLEAR_COAT)
            self.out(self.num(coat, "Finish"), "CUSTOM_DATA0")
            self.out(self.mul(rough, 0.77), "CUSTOM_DATA1")
        self.out(color, "BASE_COLOR")
        self.out(rough, "ROUGHNESS")
        self.out(metallic, "METALLIC")
        self.out(specular, "SPECULAR")
        if light is not None:
            self.out(light, "EMISSIVE_COLOR")


def compile_checked(material, code):
    if not isinstance(material, ue.Material):
        raise RuntimeError(f"Expected a Material at {DST}/Materials/{code}")
    errors = MEL.recompile_material(material)
    if errors:
        raise RuntimeError(code + "   " + " | ".join(str(x) for x in errors))
    STATE["diagnostics"]["compiled_materials"] += 1


def materials(textures):
    # Verify forces validation even when the package is already present on disk.
    verify = ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), "YunQueVerifyMaterials")
    STATE["diagnostics"]["compiled_materials"] = 0
    root = folder(DST + "/Materials")
    result = {}
    skinned = {slot for d in read("skins").values() for slot in d["slots"]}
    instanced = {slot for d in read("meshes").values() if d["category"] == "Architecture" for slot in d["slots"]}
    nanite = {slot for d in read("meshes").values() if d["nanite"] for slot in d["slots"]}
    catalog = read("materials")
    for index, (code, spec) in enumerate(catalog.items(), 1):
        cached = load(root + "/" + code)
        if cached:
            if verify:
                compile_checked(cached, code)
            result[code] = cached
            continue
        log(f"Material {index:03d}/{len(catalog)}    {code}")
        m = TOOLS.create_asset(code, root, ue.Material, ue.MaterialFactoryNew())
        if not m:
            raise RuntimeError("Unable to create " + code)
        g = Graph(m, spec, textures)
        if spec["type"] in ("Moon", "Sky"):
            g.sky()
        else:
            g.lit()
        if code in skinned:
            props(m, used_with_skeletal_mesh=True)
        if code in instanced:
            props(m, used_with_instanced_static_meshes=True)
        if code in nanite:
            props(m, used_with_nanite=True)
        MEL.layout_material_expressions(m)
        compile_checked(m, code)
        save(m)
        result[code] = m
    checkpoint(f"{len(result)} node materials")
    return result
