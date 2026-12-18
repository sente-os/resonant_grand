#include "platform.hpp"
#include "../studio/studio.hpp"
#include "gdiplus.hpp"
#include <MidiConsumer.h>
#include <MidiProducer.h>
#include <MidiRoster.h>
#include <SoundPlayer.h>
#include <cstring>

namespace studio::host {
namespace {
std::vector<int32> sources,sinks; // what the last scan listed, in its order
Str wide(const char* text){
    try{return std::filesystem::path(text).wstring();}catch(...){return L"MIDI";}
}
struct Listener:BMidiLocalConsumer {
    MidiInput& to;
    const bigtime_t start=system_time();
    explicit Listener(MidiInput& input):BMidiLocalConsumer("Resonant Grand"),to(input){}
    void Data(uchar* data,size_t length,bool atomic,bigtime_t) override {
        if(!atomic||length<3||data[0]<0x80||data[0]>=0xf0)return;
        to.receive(data[0]|unsigned(data[1])<<8|unsigned(data[2])<<16,unsigned((system_time()-start)/1000));
    }
};
}
std::vector<Str> midiInputs(){
    std::vector<Str> names;sources.clear();int32 id=0;
    while(auto* p=BMidiRoster::NextProducer(&id)){
        if(p->IsRemote()){sources.push_back(p->ID());names.push_back(wide(p->Name()));}
        p->Release();
    }
    return names;
}
std::vector<Str> midiOutputs(){
    std::vector<Str> names;sinks.clear();int32 id=0;
    while(auto* c=BMidiRoster::NextConsumer(&id)){
        if(c->IsRemote()){sinks.push_back(c->ID());names.push_back(wide(c->Name()));}
        c->Release();
    }
    return names;
}
BMidiLocalConsumer* listen(int index,MidiInput& to){
    if(index<0||index>=int(sources.size()))return nullptr;
    auto* from=BMidiRoster::FindProducer(sources[index]);
    if(!from)return nullptr;
    auto* input=new Listener(to);
    const bool ok=input->Register()==B_OK&&from->Connect(input)==B_OK;
    from->Release();
    if(ok)return input;
    hangUp(input);return nullptr;
}
void hangUp(BMidiLocalConsumer* input){
    if(input){input->Unregister();input->Release();}
}
bool MidiOut::open(int index){
    if(index==id)return true;
    close();
    if(index<0)return true;
    if(index>=int(sinks.size()))return false;
    auto* to=BMidiRoster::FindConsumer(sinks[index]);
    if(!to)return false;
    port=new BMidiLocalProducer("Resonant Grand");
    const bool ok=port->Register()==B_OK&&port->Connect(to)==B_OK;
    to->Release();
    if(!ok){close();return false;}
    id=index;return true;
}
void MidiOut::close(){
    if(port){silence();port->Unregister();port->Release();}
    port=nullptr;id=-1;
}
void MidiOut::silence(){
    if(port)for(uchar channel=0;channel<16;++channel)for(uchar control:{64,66,67,123})
        port->SprayControlChange(channel,control,0);
}
void MidiOut::send(unsigned word){
    uchar data[]={uchar(word),uchar(word>>8),uchar(word>>16)};
    port->SprayData(data,sizeof data,true);
}

Output::Output():ready(create_sem(0,"piano block played")){}
Output::~Output(){
    if(player){player->SetHasData(false);player->Stop();delete player;}
    delete_sem(ready);
}
bool Output::open(int n,int rate){
    frames=n;
    media_raw_audio_format format=media_raw_audio_format::wildcard;
    format.frame_rate=rate;format.channel_count=2;
    format.format=media_raw_audio_format::B_AUDIO_SHORT;
    format.byte_order=B_MEDIA_HOST_ENDIAN;format.buffer_size=n*4;
    player=new BSoundPlayer(&format,"Resonant Grand",[](void* self,void* out,size_t size,const media_raw_audio_format&){
        static_cast<Output*>(self)->fill(static_cast<short*>(out),int(size/4));
    },nullptr,this);
    if(player->InitCheck()!=B_OK||player->Start()!=B_OK)return false;
    player->SetHasData(true);return true;
}
bool Output::wait(bigtime_t timeout){
    status_t status;
    do status=acquire_sem_etc(ready,1,B_RELATIVE_TIMEOUT,timeout);while(status==B_INTERRUPTED);
    return status==B_OK;
}
void Output::fill(short* out,int count){
    while(count>0){
        const unsigned block=played.load();
        if(block==written.load()){
            if(block>=blocks)++gaps;
            std::memset(out,0,count*4);return;
        }
        const int n=std::min(count,frames-offset);
        std::memcpy(out,pcm[block%blocks]+offset*2,n*4);
        out+=n*2;count-=n;offset+=n;
        if(offset==frames){offset=0;++played;release_sem_etc(ready,1,B_DO_NOT_RESCHEDULE);}
    }
}
}
