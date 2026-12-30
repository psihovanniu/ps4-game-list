#include "library.hpp"
#include <cassert>
int main() {
    Lib::Store old;
    assert(old.decode(R"({"entries":[],"settings":{"theme":4}})"));
    assert(old.settings.language==0);
    assert(Locale::next(0,-1)==5 && Locale::next(5,1)==0);
    for(int i=0;i<6;i++) {
        old.settings.language=i;
        old.profile.name="Игрок A";
        Lib::Store loaded;
        assert(loaded.decode(old.encode()));
        assert(loaded.settings.language==i && loaded.settings.theme==4);
        assert(loaded.profile.name=="Игрок A");
        Locale::set(i);
        assert(*Locale::name());
        for(const auto& row:Locale::labels) assert(row[i] && *row[i]);
    }
    assert(old.decode(R"({"entries":[],"settings":{"language":"xx"}})"));
    assert(old.settings.language==0);
    assert(old.decode(R"({"entries":[],"settings":{"language":55}})"));
    assert(old.settings.language==0);
}
