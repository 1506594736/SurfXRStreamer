#pragma once
#include "surfxr/surfxr_unified.hpp"
#include <sys/socket.h>
#include <sys/wait.h>
#include <spawn.h>
#include <signal.h>
#include <unistd.h>
#include <cerrno>
#include <filesystem>
#include <atomic>
#include <memory>

namespace surfxr::transport {
// Owned by the unified control reader. No GTK calls or blocking selection
// requests on the stream, decoder or XR threads.
class ClipboardBridge {
    int fd_=-1;
    pid_t child_=-1;
    unsigned offered_=0,requested_=0;
    bool granted_=false,failed_=false;
    std::chrono::steady_clock::time_point next_{};
    void close_local(){
        if(fd_>=0){::close(fd_);fd_=-1;}
        if(child_>0){
            if(::waitpid(child_,nullptr,WNOHANG)==0){
                ::kill(child_,SIGKILL);
                while(::waitpid(child_,nullptr,0)<0&&errno==EINTR){}
            }
            child_=-1;
        }
    }
    bool launch(){
        std::error_code error;
        const auto exe=std::filesystem::read_symlink("/proc/self/exe",error);
        if(error||exe.filename()!="surfxr-viewer")return false;
        auto path=(exe.parent_path().parent_path()/"launcher/surfxr-client").string();
        int pair[2];
        if(::socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,pair))return false;
        posix_spawn_file_actions_t actions;
        if(posix_spawn_file_actions_init(&actions)){
            ::close(pair[0]);::close(pair[1]);return false;
        }
        char option[]="--clipboard-bridge";
        char* args[]{path.data(),option,nullptr};
        pid_t pid=-1;
        bool ok=!posix_spawn_file_actions_adddup2(&actions,pair[1],STDIN_FILENO);
#if defined(__GLIBC__) && __GLIBC_PREREQ(2,34)
        ok=ok&&!posix_spawn_file_actions_addclosefrom_np(&actions,3);
#endif
        ok=ok&&!posix_spawn(&pid,path.c_str(),&actions,nullptr,args,environ);
        posix_spawn_file_actions_destroy(&actions);
        ::close(pair[1]);
        if(!ok){::close(pair[0]);return false;}
        fd_=pair[0];child_=pid;
        return true;
    }
public:
    std::shared_ptr<std::atomic_bool> enabled;
    ~ClipboardBridge(){close_local();}
    void reset(){
        close_local();granted_=failed_=false;offered_=requested_=0;
    }
    void receive(unsigned gen,const Bytes& body){
        if(!gen||body.empty())return;
        if(body==Bytes{0}){reset();offered_=gen;return;}
        if(gen!=requested_||!enabled||!enabled->load())return;
        if(body==Bytes{3}){close_local();granted_=false;return;}
        if(body==Bytes{1}&&!granted_){
            granted_=launch();
            if(!granted_)failed_=true;
            return;
        }
        if(granted_&&body[0]==2&&body.size()>1&&body.size()<=16385)
            ::send(fd_,body.data()+1,body.size()-1,MSG_NOSIGNAL|MSG_DONTWAIT);
    }
    template<class Send> void tick(unsigned gen,Send send){
        if(!offered_)return;
        if(!gen||gen!=offered_){reset();return;}
        if(failed_){reset();send(Bytes{0});return;}
        if(!enabled||!enabled->load()){
            if(requested_){close_local();granted_=false;requested_=0;send(Bytes{0});}
            return;
        }
        if(!requested_){requested_=gen;send(Bytes{1});return;}
        const auto now=std::chrono::steady_clock::now();
        if(!granted_||now<next_)return;
        next_=now+std::chrono::milliseconds(100);
        std::uint8_t text[16384];
        const auto n=::recv(fd_,text,sizeof(text),MSG_TRUNC|MSG_DONTWAIT);
        if(n<0&&(errno==EAGAIN||errno==EINTR))return;
        if(n<=0){reset();send(Bytes{0});return;}
        if(n<=16384){
            Bytes message{2};message.insert(message.end(),text,text+n);send(message);
        }
    }
};
}
