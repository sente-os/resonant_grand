// What Studio asks of the system: its window, keys, dialogs, sound and MIDI.
#pragma once
#include <atomic>
#include <filesystem>
#include <string>
#include <vector>
#include <OS.h>

class BSoundPlayer;
class BMidiLocalConsumer;
class BMidiLocalProducer;

namespace studio {
class MidiInput;
namespace host {
using Str=std::wstring;
// Keys Studio handles that are not letters; letters are their capital.
enum Key {Tab=9,Return=13,Escape=27,Space=32,Left=37,Right=39};

struct Stage {
    virtual void invalidate()=0;
    virtual void cursor(int kind)=0; // 0 plain, 1 hand, 2 up and down
    virtual void pump()=0;           // keeps the window alive behind a dialog
    virtual ~Stage()=default;
};
bool shift();
bool confirm(const Str& question,const Str& yes);
void reveal(const std::filesystem::path& folder);
std::filesystem::path settings();
// kind: 0 MIDI, 1 preset, 2 WAV. Empty when cancelled.
std::filesystem::path choose(Stage* window,int kind,bool save,const Str& title,const Str& name);

std::vector<Str> midiInputs();
std::vector<Str> midiOutputs();
BMidiLocalConsumer* listen(int index,MidiInput& to);
void hangUp(BMidiLocalConsumer* input);

struct MidiOut {
    BMidiLocalProducer* port=nullptr;
    int id=-1;
    ~MidiOut(){close();}
    bool open(int index);
    void close();
    void silence();
    void send(unsigned word);
};

// Four blocks between the piano's thread and the Media Kit's.
class Output {
public:
    static constexpr int blocks=4,capacity=1024;
    Output();
    ~Output();
    bool open(int frames,int rate);
    bool full()const{return written.load()-played.load()>=blocks;}
    bool wait(bigtime_t timeout);
    short* slot(){return pcm[written.load()%blocks];}
    void submit(){++written;}
    int missed(){return gaps.exchange(0);}
private:
    BSoundPlayer* player=nullptr;
    sem_id ready;
    short pcm[blocks][capacity*2]{};
    std::atomic<unsigned> written{},played{};
    std::atomic<int> gaps{};
    int frames=0,offset=0;
    void fill(short* out,int count);
};
}
}
