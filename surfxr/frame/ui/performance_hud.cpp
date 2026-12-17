#include "surfxr/performance_hud.hpp"
#include "surfxr/vr_ui.hpp"
#include <cstdio>
#include "surfxr/localization.hpp"

namespace surfxr {
VideoFrame PerformanceHud::raster(const PerformanceOverlay& values,std::uint64_t now,std::uint64_t generation,const BandwidthOverlay::Summary& bandwidth,const GazeHudState& gaze,const SurfxrPerformance::Snapshot& surfxr_timing){
    VideoFrame frame;frame.width=width;frame.height=height;frame.stride=width*4;frame.generation=generation;
    frame.rgba.resize(std::size_t(frame.stride)*height);
    // Straight alpha, with rounded transparent corners and a quiet background.
    constexpr int radius=10;
    for(int y=0;y<int(height);++y)for(int x=0;x<int(width);++x){
        const int cx=std::clamp(x,radius,int(width)-radius-1),cy=std::clamp(y,radius,int(height)-radius-1);
        if((x-cx)*(x-cx)+(y-cy)*(y-cy)>radius*radius)continue;
        auto* pixel=frame.rgba.data()+y*frame.stride+x*4;
        pixel[0]=10;pixel[1]=18;pixel[2]=28;pixel[3]=180;
    }
    constexpr std::array<std::uint8_t,4> accent{109,226,198,255},ink{236,243,251,255},muted{176,200,222,255};
    const auto text=[&](int x,int y,const std::string& value,auto color){
        ui_text(frame.rgba.data(),width,height,frame.stride,x,y,value,2,color);
    };
    const auto number=[](double value,bool valid){
        char buf[32];if(!valid||!std::isfinite(value))return std::string("--");
        std::snprintf(buf,sizeof(buf),"%.1f",value);return std::string(buf);
    };
    const auto& timing=surfxr_timing;
    const auto delivery=values.delivery(now);
    text(14,14,"NEW FPS",accent);text(146,14,number(timing.fps,timing.fps_valid),ink);
    text(232,14,"UP TO XR",accent);text(350,14,number(timing.total_ms,timing.available)+" ms",ink);
    text(486,14,"VIDEO",accent);text(558,14,number(delivery.mbps,delivery.mbps>=0)+" Mbps",ink);
    text(14,49,"PC + LINK",muted);text(154,49,number(timing.upstream_ms,timing.available),ink);
    text(232,49,"RX TO DEC",muted);text(360,49,number(timing.decode_ms,timing.available),ink);
    text(468,49,"DEC TO XR",muted);text(600,49,number(timing.after_decode_ms,timing.available),ink);
    ui_fill(frame.rgba.data(),width,height,frame.stride,14,80,692,1,{45,58,73,255});
    text(14,97,"LAST 2S (MS)",accent);text(258,97,"MEAN",accent);
    text(378,97,"P95",accent);text(498,97,"P99",accent);text(618,97,"SD",accent);
    const char* labels[]{"NEW FRAME","XR FRAME","POSE->EST","DEC->EST"};
    for(unsigned i=0;i<PerformanceOverlay::Count;++i){
        const auto row=values.summary(static_cast<PerformanceOverlay::Metric>(i),now);
        const int y=128+i*31;text(14,y,labels[i],muted);
        text(258,y,number(row.mean,row.count),ink);text(378,y,number(row.p95,row.count),ink);
        text(498,y,number(row.p99,row.count),ink);text(618,y,number(row.stddev,row.count),ink);
    }
    text(14,263,"REUSED / SUBMITS",accent);
    text(242,263,std::to_string(delivery.repeats)+" / "+std::to_string(delivery.submits),ink);
    text(14,299,"VIDEO = PRESENTED PAYLOAD | XR = SUBMIT",muted);
    text(14,331,"EST = PREDICTED DISPLAY | TIMES IN MS",muted);
    (void)bandwidth;
    GazeHud::raster(frame,gaze,now,75);
    return frame;
}
} // namespace surfxr
