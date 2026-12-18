#include "../studio/window.hpp"
#include <Application.h>
#include <Cursor.h>
#include <Entry.h>
#include <File.h>
#include <MessageQueue.h>
#include <MessageRunner.h>
#include <Path.h>
#include <Screen.h>
#include <Window.h>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace studio {
int selftest(const fs::path& dir);
void Studio::snapshot(const fs::path& path){
    gp::Bitmap b(int(W),int(H),PixelFormat32bppPARGB);
    {gp::Graphics g(&b);Canvas c(g);draw(c);}
    png(b,path);
}
namespace {
// air/OS scales a screen and draws a bitmap in its real pixels. Haiku does
// neither: a pixel there is a pixel, and what is larger follows the font.
// The flag is an enum's, which no #ifdef sees, so it is written out:
// B_DEVICE_PIXEL_BITMAP, of any system whose BScreen has a DeviceScale().
template<class S> concept Scaled=requires(S& screen){screen.DeviceScale();};
constexpr uint32 DevicePixels=Scaled<BScreen>?0x1000:0;
template<class S> float deviceScale(S& screen){
    if constexpr(Scaled<S>)return screen.DeviceScale();
    else return 1;
}
constexpr uint32 Tick='tick',KeyCommand='keys';
int keyOf(int32 raw){
    switch(raw){
    case 0x01:return host::Escape;case 0x47:case 0x5b:return host::Return;case 0x26:return host::Tab;
    case 0x5e:return host::Space;case 0x61:return host::Left;case 0x63:return host::Right;
    case 0x4c:return 'Z';case 0x4d:return 'X';
    }
    // By place, as on a piano, whatever the keymap: Q to P and A to L.
    if(raw>=0x27&&raw<=0x30)return "QWERTYUIOP"[raw-0x27];
    if(raw>=0x3c&&raw<=0x44)return "ASDFGHJKL"[raw-0x3c];
    return -1;
}
void resetValue(Studio& s,int id){
    auto saved=s.settings;
    s.settings=library()[s.selected].settings;
    double v=id==Volume?.68:id==Tempo||id==Knob+16?1:id==Knob+14?87:id==Knob+15?0:s.get(id);
    s.settings=saved;s.change(id,v,true);
}
bool adjustable(int id){return id==Tempo||id==Volume||(id>=Knob&&id<Knob+18);}

struct PianoView:BView,host::Stage {
    Studio& s;
    std::unique_ptr<gp::Bitmap> frame;
    gp::Drawing shown;
    bool stale=true;
    int shape=-1;
    bigtime_t drawing=0;int frames=0;
    PianoView(BRect r,Studio& studio):BView(r,"piano",B_FOLLOW_ALL,B_WILL_DRAW|B_FRAME_EVENTS|B_FULL_UPDATE_ON_RESIZE),s(studio){
        SetViewColor(B_TRANSPARENT_COLOR);
    }
    void AttachedToWindow() override {
        s.window=this;MakeFocus(true);
        SetEventMask(0,B_NO_POINTER_HISTORY);FrameResized(0,0);
    }
    void DetachedFromWindow() override {s.window=nullptr;}
    float density(){BScreen screen(Window());return std::max(1.f,deviceScale(screen));}
    void FrameResized(float,float) override {
        s.resize(Bounds().IntegerWidth()+1,Bounds().IntegerHeight()+1);stale=true;Invalidate();
    }
    int across(float k){return int(std::lround((Bounds().Width()+1)*k));}
    int down(float k){return int(std::lround((Bounds().Height()+1)*k));}
    // Brings the frame up to date, and has the window show what changed in it.
    void refresh(){
        const bigtime_t t=system_time();
        const float k=density();
        const int w=across(k),h=down(k);
        stale=false;
        gp::Drawing next;
        {
            gp::Graphics g(next);g.Clear(0xff0f1110);
            g.TranslateTransform(s.ox*k,s.oy*k);g.ScaleTransform(s.scale*k,s.scale*k);
            Canvas c(g);s.draw(c);
        }
        const BRect all(0,0,w-1,h-1);
        BRegion changed(all);
        if(frame&&frame->width()==w&&frame->height()==h){
            const BRegion differ=next.changed(shown);changed.IntersectWith(&differ);
        }else frame=std::make_unique<gp::Bitmap>(w,h);
        next.paint(*frame,changed);
        shown=std::move(next);
        BRegion here;
        for(int32 i=0;i<changed.CountRects();++i){
            const BRect r=changed.RectAt(i);
            here.Include(BRect(std::floor(r.left/k),std::floor(r.top/k),std::ceil((r.right+1)/k)-1,std::ceil((r.bottom+1)/k)-1));
        }
        if(here.CountRects())Invalidate(&here);
        drawing+=system_time()-t;++frames;
    }
    void refreshIfSeen(){if(stale&&!Window()->IsHidden()&&!Window()->IsMinimized())refresh();}
    void Draw(BRect) override {
        const float k=density();
        if(stale||!frame||frame->width()!=across(k)||frame->height()!=down(k))refresh();
        const bigtime_t t=system_time();
        DrawBitmap(frame->be(),frame->be()->Bounds(),Bounds(),DevicePixels);
        drawing+=system_time()-t;
    }
    void invalidate() override {stale=true;}
    void pump() override {s.tick();refreshIfSeen();Window()->UpdateIfNeeded();}
    void cursor(int kind) override {
        if(kind==shape)return;
        shape=kind;
        BCursor c(kind==2?B_CURSOR_ID_RESIZE_NORTH_SOUTH:kind==1?B_CURSOR_ID_FOLLOW_LINK:B_CURSOR_ID_SYSTEM_DEFAULT);
        SetViewCursor(&c);
    }
    BPoint at(BPoint p)const{return {(p.x-s.ox)/s.scale,(p.y-s.oy)/s.scale};}
    template<class F> void attempt(F f){
        try{f();}catch(const std::exception&){s.msg(L"Could not complete the operation",5);}
    }
    void MouseDown(BPoint where) override {
        MakeFocus(true);
        int32 buttons=B_PRIMARY_MOUSE_BUTTON,clicks=1;
        if(auto* m=Window()->CurrentMessage()){m->FindInt32("buttons",&buttons);m->FindInt32("clicks",&clicks);}
        if(!(buttons&B_PRIMARY_MOUSE_BUTTON))return;
        SetMouseEventMask(B_POINTER_EVENTS,B_LOCK_WINDOW_FOCUS|B_NO_POINTER_HISTORY);
        const BPoint p=at(where);
        attempt([&]{
            const int id=s.pick(p.x,p.y);
            if(clicks==2&&adjustable(id))resetValue(s,id);else s.mouse(p.x,p.y,true);
        });
    }
    void MouseMoved(BPoint where,uint32 code,const BMessage*) override {
        if(code==B_EXITED_VIEW&&!s.drag){s.hot=0;s.hoverKey=-1;stale=true;return;}
        const BPoint p=at(where);attempt([&]{s.motion(p.x,p.y);});
    }
    void MouseUp(BPoint) override {attempt([&]{s.mouseUp();});}
    void key(bool down){
        int32 raw=0;auto* m=Window()->CurrentMessage();
        if(!m||m->FindInt32("key",&raw)!=B_OK||(down&&m->HasInt32("be:key_repeat")))return;
        const int k=keyOf(raw);
        if(k>=0)attempt([&]{s.key(k,down);});
    }
    void KeyDown(const char*,int32) override {key(true);}
    void KeyUp(const char*,int32) override {key(false);}
    void WindowActivated(bool active) override {if(!active){s.mouseUp();s.stopNotes();}}
    void MessageReceived(BMessage* m) override {
        float turn;
        if(m->what==B_MOUSE_WHEEL_CHANGED&&m->FindFloat("be:wheel_delta_y",&turn)==B_OK&&turn!=0){
            BPoint where;uint32 buttons;GetMouse(&where,&buttons,false);
            const BPoint p=at(where);s.scroll(p.x,p.y,turn<0?1:-1);
        }else if(m->WasDropped()&&m->HasRef("refs"))Window()->PostMessage(m);
        else BView::MessageReceived(m);
    }
};

struct PianoWindow:BWindow {
    Studio& s;
    PianoView* view;
    BMessageRunner* clock;
    PianoWindow(BRect frame,Studio& studio):BWindow(frame,"Resonant Grand",B_TITLED_WINDOW,B_ASYNCHRONOUS_CONTROLS|B_NOT_ZOOMABLE),s(studio){
        SetSizeLimits(720,10000,452,10000);
        AddChild(view=new PianoView(Bounds(),s));
        for(char key:{'O','S','R','E'}){
            auto* m=new BMessage(KeyCommand);m->AddInt32("id",key);AddShortcut(key,B_COMMAND_KEY,m);
        }
        BMessage tick(Tick);clock=new BMessageRunner(BMessenger(this),&tick,33000);
    }
    ~PianoWindow() override {delete clock;}
    // Whatever a message changed is drawn once, after it.
    void DispatchMessage(BMessage* m,BHandler* to) override {
        BWindow::DispatchMessage(m,to);
        view->refreshIfSeen();
    }
    void MessageReceived(BMessage* m) override {
        int32 id;entry_ref ref;
        if(m->what==Tick){
            // When drawing falls behind, one tick stands for all that wait.
            while(auto* late=MessageQueue()->FindMessage(Tick,0)){MessageQueue()->RemoveMessage(late);delete late;}
            s.tick();
        }else if(m->what==KeyCommand&&m->FindInt32("id",&id)==B_OK)view->attempt([&]{
            s.activate(id=='O'?MidiOpen:id=='S'?MidiSave:id=='R'?Rec:Bounce);
        });
        else if(m->FindRef("refs",&ref)==B_OK)s.load(BPath(&ref).Path());
        else BWindow::MessageReceived(m);
    }
    bool QuitRequested() override {
        if(s.recording)s.record();
        if(!s.mayDiscard())return false;
        if(s.writer.busy&&!host::confirm(L"Cancel the WAV export and quit?",L"Quit"))return false;
        s.writer.cancel=true;
        const auto folder=host::settings();
        std::error_code ec;fs::create_directories(folder,ec);
        const BRect f=Frame();
        std::ofstream(folder/"window")<<f.left<<' '<<f.top<<' '<<f.right<<' '<<f.bottom<<'\n';
        be_app->PostMessage(B_QUIT_REQUESTED);
        return true;
    }
};
BRect place(){
    const BRect screen=BScreen().Frame();
    BRect f;
    std::ifstream in(host::settings()/"window");
    if(in>>f.left>>f.top>>f.right>>f.bottom&&f.IsValid()&&screen.Contains(f.LeftTop())){
        // As large as it was left, without the bars beside what is drawn.
        const float k=std::min((f.Width()+1)/W,(f.Height()+1)/H);
        f.right=f.left+std::round(W*k)-1;f.bottom=f.top+std::round(H*k)-1;
        return f;
    }
    const float k=std::min({(screen.Width()-44)/W,(screen.Height()-72)/H,1.28f*std::max(1.f,be_plain_font->Size()/12)});
    f.Set(0,0,std::floor(W*k)-1,std::floor(H*k)-1);
    f.OffsetTo(std::floor((screen.Width()-f.Width())/2),std::floor((screen.Height()-f.Height())/2)+10);
    return f;
}
struct App:BApplication {
    std::unique_ptr<Studio> s=std::make_unique<Studio>();
    PianoWindow* window=nullptr;
    int probe=0,settled=0; // --probe: seconds, and the underruns of the first two
    App():BApplication("application/x-vnd.nefoxya-resonantgrand"){}
    void ReadyToRun() override {
        const int cores=int(std::max(1u,std::thread::hardware_concurrency()));
        s->renderThreads=std::min(8,cores);s->liveThreads=std::min(4,cores);
        s->deviceLabels();s->scan();
        window=new PianoWindow(place(),*s);window->Show();
        s->live.start(s->settings);s->live.open(s->music);
        if(s->liveThreads!=4||s->buffer!=256)s->live.devices(-1,-1,s->buffer,s->liveThreads,s->mode);
        if(probe){
            s->live.send(Command(Command::Play));
            BMessage end('prob');BMessageRunner::StartSending(be_app_messenger,&end,bigtime_t(probe)*1000000,1);
            BMessage start('sett');BMessageRunner::StartSending(be_app_messenger,&start,2000000,1);
        }
    }
    void MessageReceived(BMessage* m) override {
        if(m->what=='sett')settled=s->live.underruns;
        else if(m->what=='prob'){
            if(window->Lock()){
                auto* v=window->view;
                std::printf("device %d, underruns %d, %d of them at the start, dsp %.0f%%, frames %d, %.1f ms each, peak %.3f %.3f\n",
                    s->live.deviceState.load(),s->live.underruns.load(),settled,100*s->live.load.load(),v->frames,
                    v->drawing/1000./std::max(1,v->frames),s->live.left.load(),s->live.right.load());
                std::fflush(stdout);window->Unlock();
            }
            window->PostMessage(B_QUIT_REQUESTED);
        }else BApplication::MessageReceived(m);
    }
    void RefsReceived(BMessage* m) override {if(window)window->PostMessage(m);}
    void ArgvReceived(int32 count,char** args) override {
        for(int i=1;i<count;++i){
            entry_ref ref;
            if(get_ref_for_path(args[i],&ref)!=B_OK||!BEntry(&ref).Exists())continue;
            BMessage open(B_REFS_RECEIVED);open.AddRef("refs",&ref);PostMessage(&open);
        }
    }
};
}
}
int main(int argc,char** argv){
    if(argc==3&&!std::strcmp(argv[1],"--selftest")){
        BApplication app("application/x-vnd.nefoxya-resonantgrand-test");
        try{return studio::selftest(argv[2]);}
        catch(const std::exception& e){std::fprintf(stderr,"failed: %s\n",e.what());return 1;}
    }
    studio::App app;
    if(argc>=3&&!std::strcmp(argv[1],"--probe")){
        app.probe=std::max(1,std::atoi(argv[2]));
        if(argc>3)app.s->buffer=std::clamp(std::atoi(argv[3]),128,1024);
    }
    app.Run();
    return 0;
}
