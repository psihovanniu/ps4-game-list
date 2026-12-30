#include "player_data.hpp"
#include "achievements.hpp"
#include <cassert>
#include <unistd.h>
int main(){
    char dir[]="/tmp/profile-XXXXXX";
    assert(mkdtemp(dir));
    std::string file=std::string(dir)+"/achievements.json", data;
    Achievements::Store store;
    assert(store.load(file) && store.canSave());
    assert(store.save());
    assert(Lib::Store::writeAtomic(file, R"({"unlocked":["first"]})"));
    assert(store.load(file) && store.has("first"));
    assert(store.save());
    assert(Lib::Store::readFile(file+".bak",data) && data.find("first")!=std::string::npos);
    assert(Lib::Store::writeAtomic(file+".bak",R"({"unlocked":["backup"]})"));
    assert(Lib::Store::writeAtomic(file,"{"));
    assert(!store.load(file) && store.has("backup") && !store.save());
    assert(Lib::Store::readFile(file,data) && data=="{");
    unlink(file.c_str());
    assert(!store.load(file) && store.has("backup") && !store.save());
    assert(Lib::Store::writeAtomic(file,"{"));
    unlink((file+".bak").c_str());
    assert(!store.load(file) && !store.canSave());
    unlink(file.c_str());
    PlayerData::Store player;
    file=std::string(dir)+"/player_data.json";
    assert(player.load(file));
    player.setMinutes(123, 75);
    assert(player.save() && player.save());
    assert(Lib::Store::writeAtomic(file,"bad"));
    assert(player.load(file) && player.get(123).minutes==75);
    assert(Lib::Store::writeAtomic(file+".bak","bad2"));
    assert(!player.load(file) && !player.save());
    assert(Lib::Store::readFile(file,data) && data=="bad");
    assert(Lib::Store::readFile(file+".bak",data) && data=="bad2");
    unlink(file.c_str());
    unlink((file+".bak").c_str());
    rmdir(dir);
}
