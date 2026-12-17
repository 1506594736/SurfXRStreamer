#include "capture.hpp"
extern "C" {
#include <libavutil/opt.h>
}

namespace surfxr::transport::desktop {
namespace {void avcheck(int code,const char* error){require(code>=0,error);}}
Encoder::Encoder(Capture& capture,unsigned fps,unsigned bitrate,bool h264_only){
    // Probe real driver initialization at the requested extent. On hybrid PCs
    // a visible NVIDIA adapter may lack a usable encoder or free sessions.
    Com<IDXGIDevice> dxgi;Com<IDXGIAdapter> source;DXGI_ADAPTER_DESC description{};
    check(capture.device()->QueryInterface(IID_PPV_ARGS(&dxgi)),"desktop_encoder_source_device");
    check(dxgi->GetAdapter(&source),"desktop_encoder_source_adapter");
    check(source->GetDesc(&description),"desktop_encoder_source_description");
    const bool local_upload=description.VendorId==0x1002||description.VendorId==0x8086;
    for(bool h264:{false,true}){
        if(!h264&&h264_only)continue;
        for(bool local:{false,true}){
            if(local&&!local_upload)continue;
            try{
                open(capture,fps,bitrate,h264,local);
                require(codec_->extradata&&codec_->extradata_size>0&&codec_->extradata_size<=65536,
                        "desktop_encoder_missing_configuration");
                return;
            }catch(const std::runtime_error&){
                close();
                if(h264&&(local||!local_upload))throw;
            }catch(...){close();throw;}
        }
    }
    fail("desktop_no_hardware_encoder");
}
void Encoder::open(Capture& capture,unsigned fps,unsigned bitrate,bool h264,bool local){

    encode_device_=capture.device();encode_context_=capture.context();
    Com<IDXGIDevice> dxgi;Com<IDXGIAdapter> source;DXGI_ADAPTER_DESC description{};
    check(capture.device()->QueryInterface(IID_PPV_ARGS(&dxgi)),"desktop_encoder_source_device");check(dxgi->GetAdapter(&source),"desktop_encoder_source_adapter");check(source->GetDesc(&description),"desktop_encoder_source_description");
    if(description.VendorId!=0x10de){
        if(!local){
            Com<IDXGIFactory1> factory;check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"desktop_encoder_factory");Com<IDXGIAdapter1> nvidia;
            for(unsigned index=0;;++index){
                Com<IDXGIAdapter1> candidate;
                const auto result=factory->EnumAdapters1(index,&candidate);
                if(result==DXGI_ERROR_NOT_FOUND)break;
                check(result,"desktop_adapter_enumeration");
                DXGI_ADAPTER_DESC1 d{};check(candidate->GetDesc1(&d),"desktop_encoder_adapter_description");
                if(d.VendorId==0x10de){nvidia=candidate;break;}
            }
            require(nvidia.Get()!=nullptr,"desktop_cross_adapter_unavailable");
            encode_context_.Reset();encode_device_.Reset();
            check(D3D11CreateDevice(nvidia.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&encode_device_,nullptr,&encode_context_),"desktop_cross_adapter_device");
        }else{
            // QSV and AMF share a bounded NV12 upload path. Avoid driver-specific
            // BGRA conversion matrices and passing an unrelated adapter's device.
            require(description.VendorId==0x1002||description.VendorId==0x8086,"desktop_no_hardware_encoder");
            const auto width=static_cast<int>(capture.display().encoded_width);
            const auto height=static_cast<int>(capture.display().encoded_height);
            conversion_=sws_getContext(width,height,AV_PIX_FMT_BGRA,width,height,AV_PIX_FMT_NV12,SWS_FAST_BILINEAR,nullptr,nullptr,nullptr);
            require(conversion_,"desktop_nv12_conversion");
            const auto* matrix=sws_getCoefficients(SWS_CS_ITU709);
            avcheck(sws_setColorspaceDetails(conversion_,matrix,1,matrix,0,0,1<<16,1<<16),"desktop_nv12_color");
        }
        D3D11_TEXTURE2D_DESC staging{};capture.texture()->GetDesc(&staging);staging.BindFlags=0;staging.MiscFlags=0;staging.Usage=D3D11_USAGE_STAGING;staging.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        check(capture.device()->CreateTexture2D(&staging,nullptr,&staging_),"desktop_cross_adapter_staging");
    }
    const bool amd=description.VendorId==0x1002;
    const auto* name=h264?(!conversion_?"h264_nvenc":amd?"h264_amf":"h264_qsv"):
                           (!conversion_?"hevc_nvenc":amd?"hevc_amf":"hevc_qsv");
    const AVCodec* encoder=avcodec_find_encoder_by_name(name);
    require(encoder,"desktop_encoder_backend_unavailable");
    codec_=avcodec_alloc_context3(encoder);require(codec_,"desktop_encoder_allocation");
    codec_->width=static_cast<int>(capture.display().encoded_width);
    codec_->height=static_cast<int>(capture.display().encoded_height);
    if(conversion_)codec_->pix_fmt=AV_PIX_FMT_NV12;
    else{
        device_=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_D3D11VA);require(device_,"desktop_encoder_device_allocation");
        auto* hw=reinterpret_cast<AVHWDeviceContext*>(device_->data);auto* dx=reinterpret_cast<AVD3D11VADeviceContext*>(hw->hwctx);
        dx->device=encode_device_.Get();dx->device->AddRef();dx->device_context=encode_context_.Get();dx->device_context->AddRef();avcheck(av_hwdevice_ctx_init(device_),"desktop_encoder_device_init");
        frames_=av_hwframe_ctx_alloc(device_);require(frames_,"desktop_encoder_frames_allocation");
        auto* pool=reinterpret_cast<AVHWFramesContext*>(frames_->data);pool->format=AV_PIX_FMT_D3D11;pool->sw_format=AV_PIX_FMT_BGRA;pool->width=static_cast<int>(capture.display().encoded_width);pool->height=static_cast<int>(capture.display().encoded_height);pool->initial_pool_size=3;
        auto* textures=reinterpret_cast<AVD3D11VAFramesContext*>(pool->hwctx);textures->BindFlags=D3D11_BIND_RENDER_TARGET;
        avcheck(av_hwframe_ctx_init(frames_),"desktop_encoder_frames_init");
        codec_->pix_fmt=AV_PIX_FMT_D3D11;
        codec_->hw_frames_ctx=av_buffer_ref(frames_);
        require(codec_->hw_frames_ctx,"desktop_encoder_pool_reference");
    }
    codec_->time_base={1,static_cast<int>(fps)};codec_->framerate={static_cast<int>(fps),1};codec_->bit_rate=static_cast<std::int64_t>(bitrate)*1000000;codec_->rc_max_rate=codec_->bit_rate;codec_->rc_buffer_size=static_cast<int>(codec_->bit_rate/fps*2);codec_->gop_size=static_cast<int>(fps);codec_->max_b_frames=0;
    // Desktop duplication preserves sRGB code values; encoding does not change their transfer curve.
    codec_->color_range=AVCOL_RANGE_MPEG;codec_->colorspace=AVCOL_SPC_BT709;codec_->color_primaries=AVCOL_PRI_BT709;codec_->color_trc=AVCOL_TRC_IEC61966_2_1;
    codec_->flags|=AV_CODEC_FLAG_GLOBAL_HEADER|AV_CODEC_FLAG_LOW_DELAY;
    if(!conversion_){
        avcheck(av_opt_set(codec_->priv_data,"preset","p1",0),"desktop_encoder_preset");avcheck(av_opt_set(codec_->priv_data,"tune","ull",0),"desktop_encoder_tune");
        avcheck(av_opt_set(codec_->priv_data,"rc","cbr",0),"desktop_encoder_rc");avcheck(av_opt_set_int(codec_->priv_data,"zerolatency",1,0),"desktop_encoder_latency");avcheck(av_opt_set_int(codec_->priv_data,"forced-idr",1,0),"desktop_encoder_idr");
        avcheck(av_opt_set_int(codec_->priv_data,"delay",0,0),"desktop_encoder_delay");
    }else{
        avcheck(av_opt_set_int(codec_->priv_data,"forced_idr",1,0),"desktop_encoder_idr");
        if(amd){
            avcheck(av_opt_set(codec_->priv_data,"usage","ultralowlatency",0),"desktop_amf_usage");
            avcheck(av_opt_set(codec_->priv_data,"quality","speed",0),"desktop_amf_quality");
            avcheck(av_opt_set(codec_->priv_data,"rc","cbr",0),"desktop_amf_cbr");
        }else{
            avcheck(av_opt_set_int(codec_->priv_data,"async_depth",1,0),"desktop_qsv_depth");
            avcheck(av_opt_set(codec_->priv_data,"preset","veryfast",0),"desktop_qsv_preset");
        }
    }
    avcheck(avcodec_open2(codec_,encoder,nullptr),!conversion_?"desktop_nvenc_open_failed":amd?"desktop_amf_open_failed":"desktop_qsv_open_failed");
    frame_=av_frame_alloc();packet_=av_packet_alloc();require(frame_&&packet_,"desktop_encoder_packet_allocation");
}
Encoder::~Encoder(){close();}
void Encoder::close()noexcept{sws_freeContext(conversion_);conversion_=nullptr;av_packet_free(&packet_);av_frame_free(&frame_);avcodec_free_context(&codec_);av_buffer_unref(&frames_);av_buffer_unref(&device_);
    staging_.Reset();encode_context_.Reset();encode_device_.Reset();}
Bytes Encoder::configuration()const{require(codec_->extradata_size>0,"desktop_encoder_missing_configuration");return Bytes(codec_->extradata,codec_->extradata+codec_->extradata_size);}
Encoded Encoder::encode(Capture& capture,bool idr,std::uint64_t timestamp){
    if(conversion_){
        if(!frame_->buf[0]){
            frame_->format=codec_->pix_fmt;frame_->width=codec_->width;frame_->height=codec_->height;
            avcheck(av_frame_get_buffer(frame_,32),"desktop_nv12_frame");
        }
        avcheck(av_frame_make_writable(frame_),"desktop_nv12_writable");
        capture.context()->CopyResource(staging_.Get(),capture.texture());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        check(capture.context()->Map(staging_.Get(),0,D3D11_MAP_READ,0,&mapped),"desktop_nv12_read");
        const auto* pixels=static_cast<const uint8_t*>(mapped.pData);
        const auto pitch=static_cast<int>(mapped.RowPitch);
        const int lines=sws_scale(conversion_,&pixels,&pitch,0,codec_->height,frame_->data,frame_->linesize);
        capture.context()->Unmap(staging_.Get(),0);
        require(lines==codec_->height,"desktop_nv12_scale");
    }else{
        av_frame_unref(frame_);avcheck(av_hwframe_get_buffer(frames_,frame_,0),"desktop_encoder_frame");
        auto* texture=reinterpret_cast<ID3D11Texture2D*>(frame_->data[0]);const auto slice=static_cast<UINT>(reinterpret_cast<std::uintptr_t>(frame_->data[1]));
        if(staging_){
            capture.context()->CopyResource(staging_.Get(),capture.texture());D3D11_MAPPED_SUBRESOURCE mapped{};
            check(capture.context()->Map(staging_.Get(),0,D3D11_MAP_READ,0,&mapped),"desktop_cross_adapter_read");
            encode_context_->UpdateSubresource(texture,slice,nullptr,mapped.pData,mapped.RowPitch,0);capture.context()->Unmap(staging_.Get(),0);
        }else encode_context_->CopySubresourceRegion(texture,slice,0,0,0,capture.texture(),0,nullptr);
    }
    frame_->pts=pts_++;frame_->pict_type=idr?AV_PICTURE_TYPE_I:AV_PICTURE_TYPE_NONE;
    avcheck(avcodec_send_frame(codec_,frame_),"desktop_encoder_send");Encoded output;output.timestamp=timestamp;
    if(conversion_){
        require(pending_.size()<4,"desktop_encoder_latency_bound");
        pending_.emplace_back(frame_->pts,timestamp);
    }
    const auto received=avcodec_receive_packet(codec_,packet_);
    if(conversion_&&received==AVERROR(EAGAIN))return {};
    avcheck(received,"desktop_encoder_delayed_output");
    if(conversion_){
        require(packet_->pts==pending_.front().first,"desktop_encoder_source_mismatch");
        output.timestamp=pending_.front().second;
        pending_.pop_front();
    }else require(packet_->pts==frame_->pts,"desktop_encoder_source_mismatch");
    require(packet_->size>0&&packet_->size<=8*1024*1024,"desktop_encoder_packet_bound");output.idr=(packet_->flags&AV_PKT_FLAG_KEY)!=0;output.bytes.assign(packet_->data,packet_->data+packet_->size);av_packet_unref(packet_);return output;
}
}
