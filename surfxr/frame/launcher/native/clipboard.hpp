#pragma once
#include <gtk/gtk.h>
#include <glib-unix.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>

namespace surfxr::launcher {
// Separate process: GTK needs a live display loop to keep owning a selection.
// stdin is an inherited private sequenced socket, never a shell or a text log.
class ClipboardWindow {
    GtkClipboard* selection=nullptr;
    unsigned revision=0;
    bool pending=false,dirty=false;
    std::string last;
    static void changed(GtkClipboard*,GdkEventOwnerChange*,gpointer user){
        auto& self=*static_cast<ClipboardWindow*>(user);
        ++self.revision;self.dirty=true;
    }
    struct Request {ClipboardWindow* owner;unsigned revision;};
    static void received(GtkClipboard*,const gchar* value,gpointer data){
        auto request=static_cast<Request*>(data);
        auto& self=*request->owner;
        const bool current=self.revision==request->revision;
        delete request;
        self.pending=false;
        if(!current)return;
        if(!value||!*value||std::strlen(value)>16384){self.last.clear();return;}
        if(self.last==value)return;
        self.last=value;
        ::send(0,value,self.last.size(),MSG_NOSIGNAL|MSG_DONTWAIT);
    }
    static gboolean tick(gpointer user){
        auto& self=*static_cast<ClipboardWindow*>(user);
        if(self.dirty&&!self.pending){
            self.dirty=false;self.pending=true;
            gtk_clipboard_request_text(self.selection,received,new Request{&self,self.revision});
        }
        return G_SOURCE_CONTINUE;
    }
    static gboolean input(gint fd,GIOCondition events,gpointer user){
        auto& self=*static_cast<ClipboardWindow*>(user);
        char data[16385];
        const auto n=::recv(fd,data,sizeof(data),MSG_DONTWAIT|MSG_TRUNC);
        if(n<=0||(events&(G_IO_HUP|G_IO_ERR))){gtk_main_quit();return G_SOURCE_REMOVE;}
        if(n<=16384&&g_utf8_validate(data,n,nullptr)){
            ++self.revision;self.dirty=false;
            self.last.assign(data,n);
            gtk_clipboard_set_text(self.selection,data,static_cast<int>(n));
        }
        return G_SOURCE_CONTINUE;
    }
public:
    int run(){
        int kind=0;socklen_t size=sizeof(kind);
        if(getsockopt(0,SOL_SOCKET,SO_TYPE,&kind,&size)||kind!=SOCK_SEQPACKET)return 2;
        // XWayland permits background clipboard access on compatible desktops.
        if(g_getenv("DISPLAY"))gdk_set_allowed_backends("x11,wayland");
        if(!gtk_init_check(nullptr,nullptr))return 3;
        selection=gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
        if(!selection||!gdk_display_supports_selection_notification(gdk_display_get_default()))return 4;
        g_signal_connect(selection,"owner-change",G_CALLBACK(changed),this);
        g_unix_fd_add(0,GIOCondition(G_IO_IN|G_IO_HUP|G_IO_ERR),input,this);
        g_timeout_add(100,tick,this);
        gtk_main();
        return 0;
    }
};
}
