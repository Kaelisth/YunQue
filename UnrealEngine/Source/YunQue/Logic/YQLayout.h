#pragma once
#include "YQSpatial.h"

namespace YQ
{
enum class Section : int
{
    Plinth, Lacquer, Capital, Screen, Paving, Arcade, Drum, Edge, Tower,
    Rail, EndRail, Corner, Bell, WindHouse, Gable, Light, Disk, Pointer,
    RailBarrier, TempleBarrier, EndBarrier, Ground, Total
};
constexpr int SectionCount=static_cast<int>(Section::Total);
inline constexpr std::array<const char*,SectionCount> ComponentName{{
    "LotusStones","RedColumns","Dougong","LatticeDoors","MirrorWalk","Eaves","Drum",
    "Coping","ThirtySixTowers","LotusRail","ReturnRails","CornerFinials","EaveBells",
    "WindHouses","EndGables","Lanterns","AstralInlays","JadePointers",
    "RailSideCollision","TempleSideCollision","EndCollision","FloorCollision"
}};
inline constexpr std::array<const char*,SectionCount> StaticAsset{{
    "SM_Sumeru_white_lotus_close","SM_Column_vermilion_close","SM_Dou_gong_tier_0",
    "SM_Gate_lattice_0","SM_Pavement_black_marble_coursing","SM_Sweep_clay_gilt_0",
    "SM_Sky_drum_carved","SM_Bronze_edging","SM_Watchtower_three_roofs_0",
    "SM_Cast_lotus_rail_0","SM_BronzeReturn","SM_LotusCorner","SM_SanqingBell",
    "SM_WindHouse","SM_PaintedGable","SM_ReturnLight","SM_AstralInlay","SM_JadePointer",
    "Cube","Cube","Cube","Cube"
}};
inline bool CollisionOnly(Section s){return static_cast<int>(s)>=static_cast<int>(Section::RailBarrier);}
struct Instance
{
    Section section{};
    V origin{};
    double yaw=0.;
    V scale{1.,1.,1.};
};
struct Promenade
{
    static constexpr int Steps=4*Hall::Bays;
    static constexpr int RailsPerBay=82;
    static constexpr double RailPitch=Hall::Bay/RailsPerBay;
    static constexpr double BarrierWidth=72.;
    static constexpr double BarrierHeight=1060.;
    static constexpr double GuardOverlap=12.;
    static constexpr double BellRadius=Hall::Radius-1025.;
    static constexpr double BellZ=4614.;
    static constexpr double DiskRadius=Hall::Radius-2102.7;
    static constexpr double BellSpacing=Hall::Bay;
    static constexpr V One{1.,1.,1.};
    static constexpr double BellAt(int i)
    {
        return Hall::Start+(i+.688)*BellSpacing;
    }
    template<class Emit> static void Build(Emit&& emit)
    {
        auto place=[&](Section section,double at,double radius,double z=0.,V scale=One)
        {
            emit(Instance{section,Hall::Place(at,radius,z),-at/Hall::Radius,scale});
        };
        // Each bay is four complete column spans. Use the original detailed
        // module throughout, with no camera-space scaling of distant structures.
        constexpr double R=Hall::Radius;
        for(int i=0;i<=Steps;++i)
        {
            const double s=Hall::Start+i*Hall::Span;
            place(Section::Plinth,s,R);
            place(Section::Lacquer,s,R);
            place(Section::Capital,s,R);
            place(Section::Plinth,s,R+2655.,0.,{.782,.782,.782});
            place(Section::Lacquer,s,R+2655.,-202.9,{.782,.782,1.04});
            place(Section::Capital,s,R+2655.,0.,{.766,.766,1.});
            if (i==Steps) continue;
            for(Section k : {Section::Screen,Section::Paving,Section::Arcade,Section::Drum})
                place(k,s+.5*Hall::Span,R);
        }
        for(int i=0;i<Hall::Bays;++i)
        {
            const double s=Hall::Start+i*Hall::Bay;
            const double width=i==12?.63:.798;
            const double setback=i==12?1677.:915.5;
            place(Section::Edge,s+.5*Hall::Bay,R);
            place(Section::Tower,s+1.18*Hall::Span,R+setback,0.,{width,width*.89,1.});
            place(Section::Bell,BellAt(i),BellRadius,BellZ);
            place(Section::WindHouse,s+.785*Hall::Bay,R+1300.);
            // A single inset jade mark advances clockwise with each eave bell.
            // The dial is inside the first row of stone, centred between radial joints.
            place(Section::Disk,BellAt(i),DiskRadius);
            emit(Instance{Section::Pointer,Hall::Place(BellAt(i),DiskRadius),
                          Hall::Facing(BellAt(i))+Turn*i/Hall::Bays,One});
            for(int j=0;j<RailsPerBay;++j)
                place(Section::Rail,s+j*RailPitch,Hall::Rail);
        }
        place(Section::EndRail,Hall::Start,Hall::Rail);
        place(Section::EndRail,Hall::End,Hall::Rail);
        place(Section::Corner,Hall::End,Hall::Rail);

        for(double station : {Hall::Start,Hall::End})
        {
            place(Section::Gable,station,R);
            // Centres of the two existing return posts. The lanterns stay beyond the body stop.
            for(double delta : {224.75,1573.25}) place(Section::Light,station,Hall::Rail+delta);
        }

        // Invisible engine collision. The near face of each 1 m cube follows
        // the chord, with sub-centimetre sag and overlapping ends. Analytic
        // projection runs further inside so a capsule slides over joints cleanly.
        constexpr double upper=Hall::Outside,lower=Hall::Inside;
        const double halfAngle=Hall::WallStep/(2.*R);
        const double c=std::cos(halfAngle),t=std::tan(halfAngle);
        for(int i=0;i<Hall::WallSlices;++i)
        {
            const double s=Hall::Start+Hall::WallStep*(i+.5);
            for (int k=0;k<2;++k)
            {
                const double surface=(k?upper:lower)*c;
                const double radius=surface+(k?.5:-.5)*BarrierWidth;
                const double length=2.*((radius+BarrierWidth)*t+GuardOverlap);
                place(k?Section::TempleBarrier:Section::RailBarrier,s,radius,
                      BarrierHeight*.5-38.,V{BarrierWidth,length,BarrierHeight}*.01);
            }
            const double length=2.*((upper+75.)*t+GuardOverlap);
            place(Section::Ground,s,(upper+lower)*.5,-27.5,
                  V{upper-lower+148.,length,55.}*.01);
        }
        const double middle=(upper+lower)*.5;
        for (int j=0;j<2;++j)
        {
            const double station=j?Hall::End-Hall::Gate:Hall::Start+Hall::Gate;
            const V center=Hall::Place(station,middle,BarrierHeight*.5-38.)+
                           Hall::Forward(station)*((j?.5:-.5)*BarrierWidth);
            emit(Instance{Section::EndBarrier,center,-station/R,
                          V{upper-lower+2.*BarrierWidth,BarrierWidth,BarrierHeight}*.01});
        }
    }
};
} // namespace YQ
