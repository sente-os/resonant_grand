#include "platform.hpp"
#include "gdiplus.hpp"
#include <Alert.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Looper.h>
#include <Node.h>
#include <Path.h>
#include <Roster.h>
#include <Window.h>
#include <sys/stat.h>

namespace studio::host {
using Gdiplus::utf8;
bool shift(){return modifiers()&B_SHIFT_KEY;}
bool confirm(const Str& question,const Str& yes){
    auto* alert=new BAlert("Resonant Grand",utf8(question).c_str(),"Cancel",utf8(yes).c_str(),nullptr,
                           B_WIDTH_AS_USUAL,B_WARNING_ALERT);
    alert->SetShortcut(0,B_ESCAPE);
    return alert->Go()==1;
}
void reveal(const std::filesystem::path& folder){
    entry_ref ref;
    if(get_ref_for_path(folder.c_str(),&ref)==B_OK)be_roster->Launch(&ref);
}
std::filesystem::path settings(){
    BPath path;
    if(find_directory(B_USER_SETTINGS_DIRECTORY,&path)!=B_OK)return {};
    return std::filesystem::path(path.Path())/"Resonant Grand";
}
namespace {
bool matches(const char* name,int kind){
    const BString n(name);
    if(kind==0)return n.IEndsWith(".mid")||n.IEndsWith(".midi");
    return n.IEndsWith(kind==1?".rgp":".wav");
}
struct NameFilter:BRefFilter {
    int kind;
    explicit NameFilter(int k):kind(k){}
    bool Filter(const entry_ref* ref,BNode* node,struct stat_beos*,const char*) override {
        struct stat st;
        return node->GetStat(&st)!=B_OK||!S_ISREG(st.st_mode)||matches(ref->name,kind);
    }
};
struct Answer:BLooper {
    sem_id done=create_sem(0,"file chosen");
    std::filesystem::path path;
    Answer():BLooper("file panel"){}
    ~Answer() override {delete_sem(done);}
    void MessageReceived(BMessage* m) override {
        entry_ref ref;const char* name=nullptr;
        if(m->what==B_REFS_RECEIVED&&m->FindRef("refs",&ref)==B_OK)path=BPath(&ref).Path();
        else if(m->what==B_SAVE_REQUESTED&&m->FindRef("directory",&ref)==B_OK&&m->FindString("name",&name)==B_OK)
            path=std::filesystem::path(BPath(&ref).Path())/name;
        else if(m->what!=B_CANCEL){BLooper::MessageReceived(m);return;}
        release_sem(done);
    }
};
}
std::filesystem::path choose(Stage* window,int kind,bool save,const Str& title,const Str& name){
    auto* answer=new Answer;answer->Run();
    BMessenger to(answer);
    NameFilter filter(kind);
    auto* panel=new BFilePanel(save?B_SAVE_PANEL:B_OPEN_PANEL,&to,nullptr,B_FILE_NODE,false,nullptr,
                               save?nullptr:&filter,false,true);
    if(panel->Window()->Lock()){panel->Window()->SetTitle(utf8(title).c_str());panel->Window()->Unlock();}
    if(save)panel->SetSaveText(utf8(name).c_str());
    panel->Show();
    status_t status;
    while((status=acquire_sem_etc(answer->done,1,B_RELATIVE_TIMEOUT,30000))==B_TIMED_OUT||status==B_INTERRUPTED)
        if(window)window->pump();
    delete panel;
    std::filesystem::path path;
    if(answer->Lock()){path=answer->path;answer->Quit();}
    if(save&&!path.empty()&&!matches(path.filename().c_str(),kind)){
        static const char* extensions[]={".mid",".rgp",".wav"};
        path+=extensions[kind];
        // The panel asked about the name as it was typed.
        if(std::filesystem::exists(path)&&!confirm(L"“"+path.filename().wstring()+L"” already exists. Replace it?",L"Replace"))return {};
    }
    return path;
}
}
