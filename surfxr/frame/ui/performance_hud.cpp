#include "surfxr/performance_hud.hpp"
#include "surfxr/vr_ui.hpp"
#include <cstdio>
#include "surfxr/localization.hpp"

namespace surfxr {
VideoFrame PerformanceHud::raster(const PerformanceOverlay& values,std::uint64_t now,std::uint64_t generation,const BandwidthOverlay::Summary& bandwidth,const GazeHudState& gaze,const SurfxrPerformance::Snapshot& surfxr_timing,const RemoteSettingsSnapshot& state,bool details){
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
    const auto& pc=state.performance;
    const bool fresh=pc.fresh(now),sample=fresh&&pc.encode_us>0&&timing.available;
    const auto& caps=state.capabilities;
    const unsigned hz=fresh?pc.hz:caps.vr_stream_framerate;
    const double budget=hz?1000.0/hz:0;
    const auto tr=[](const char* key){return i18n::translate(key);};
    const auto row=[&](int x,int y,unsigned w,const char* key,const std::string& value,bool warn=false){
        unsigned size=2;
        if(ui_text_size(value,2).width+ui_text_size(key,2).width+8>w)size=1;
        text(x,y,key,muted);
        const auto span=std::min(w,ui_text_size(value,size).width);
        ui_text(frame.rgba.data(),width,height,frame.stride,x+w-span,y,value,size,
                warn?std::array<std::uint8_t,4>{255,186,88,255}:ink);
    };
    const auto divider=[&](int y){ui_fill(frame.rgba.data(),width,height,frame.stride,14,y,692,1,{45,68,84,255});};
    const bool slow=hz&&timing.fps_valid&&timing.fps<hz*.9;
    row(14,14,204,"New FPS",number(timing.fps,timing.fps_valid),slow);
    row(244,14,218,"Up to XR",number(timing.total_ms,timing.available)+" ms");
    row(485,14,220,"Video",number(delivery.mbps,delivery.mbps>=0)+" Mbps");
    divider(44);
    text(14,60,"SteamVR",accent);
    text(244,60,"Timing (ms)",accent);
    text(485,60,"Stream",accent);
    const auto phase=[&](int y,const char* name,double ms,bool valid){
        row(244,y,218,name,number(ms,valid),valid&&budget&&ms>budget);
    };
    phase(92,"Game",pc.game_us*.001,sample);
    phase(124,"Compositor",pc.compose_us*.001,sample);
    phase(156,"Encode",pc.encode_us*.001,sample);
    phase(188,"Network est.",pc.network_us*.001,sample&&pc.network_us);
    phase(220,"Receive-dec",timing.decode_ms,timing.available);
    phase(252,"Dec to XR",timing.after_decode_ms,timing.available);
    row(14,92,204,"Target FPS",hz?std::to_string(hz):"--");
    row(14,124,204,"Codec",caps.active_codec==1?"H.264":caps.active_codec==2?"HEVC":"--");
    row(14,156,204,"Rate mode",fresh?tr(pc.adaptive?"Adaptive":"Fixed"):"--");
    row(14,188,204,"Limit",fresh?(pc.limit?std::to_string(pc.limit)+" Mbps":tr("Uncapped")):"--");
    row(14,220,204,"Gaze",tr(gaze.active?"On":"Off"));
    row(14,252,204,"Reused",std::to_string(delivery.repeats)+" / "+std::to_string(delivery.submits));
    const char* quality=fresh?"Custom":"--";
    if(fresh)for(const auto& p:surfxr_vr_quality_profiles())
        if(pc.width==p.render_width&&pc.height==p.render_height)quality=p.name;
    row(485,92,220,"Tier",tr(quality));
    row(485,124,220,"Per eye",fresh?std::to_string(pc.width)+"x"+std::to_string(pc.height):"--");
    row(485,156,220,"PC + link",number(timing.upstream_ms,timing.available)+" ms");
    const auto frames=values.summary(PerformanceOverlay::NewFrame,now);
    row(485,188,220,"P95",number(frames.p95,frames.count)+" ms");
    row(485,220,220,"P99",number(frames.p99,frames.count)+" ms");
    row(485,252,220,"Frame SD",number(frames.stddev,frames.count)+" ms");
    divider(282);
    const char* hint=!timing.available?"Waiting for video":!sample?"PC timing unavailable":
        !slow?"Tracking upload to XR submit":pc.game_us+pc.compose_us>budget*1000?"Check game GPU load":
        pc.encode_us>budget*1000?"Check encoder load":pc.network_us>budget*1000?"Check link quality":
        timing.decode_ms>budget?"Check decoding":"Inspect frame pacing";
    text(14,301,hint,slow?std::array<std::uint8_t,4>{255,186,88,255}:accent);
    text(14,333,"Video payload / network estimated / 2s frame stats",muted);
    (void)bandwidth;
    if(details){
        divider(367);
        text(14,382,"Frame (ms)",accent);text(258,382,"Mean",accent);
        text(378,382,"P95",accent);text(498,382,"P99",accent);text(618,382,"SD",accent);
        const char* labels[]{"New frame","XR frame","Pose->est","Dec->est"};
        for(unsigned i=0;i<PerformanceOverlay::Count;++i){
            const auto metric=values.summary(static_cast<PerformanceOverlay::Metric>(i),now);
            const int y=415+i*33;text(14,y,labels[i],ink);
            text(258,y,number(metric.mean,metric.count),ink);
            text(378,y,number(metric.p95,metric.count),ink);
            text(498,y,number(metric.p99,metric.count),ink);
            text(618,y,number(metric.stddev,metric.count),ink);
        }
        return frame;
    }
    GazeHud::raster(frame,gaze,now,75);
    return frame;
}
} // namespace surfxr
