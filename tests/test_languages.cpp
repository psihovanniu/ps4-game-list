#include "library.hpp"
#include <cassert>
#include "achievement_list.hpp"
#include "trophy_locale.hpp"
int main() {
    Lib::Store old;
    assert(old.decode(R"({"entries":[],"settings":{"theme":4}})"));
    assert(old.settings.language==0);
    assert(Locale::next(0,-1)==5 && Locale::next(5,1)==0);
    Catalog::Database database;
    Recommendations::Statistics stats;
    AchievementList::expand(stats,database,old);
    const auto original = stats.achievements;
    assert(original.size()==100);
    for(int i=0;i<6;i++) {
        old.settings.language=i;
        old.profile.name="Игрок A";
        Lib::Store loaded;
        assert(loaded.decode(old.encode()));
        assert(loaded.settings.language==i && loaded.settings.theme==4);
        assert(loaded.profile.name=="Игрок A");
        Locale::set(i);
        assert(*Locale::name());
        AchievementList::expand(stats,database,loaded);
        for (size_t j=0;j<original.size();++j) {
            const auto& a=stats.achievements.at(j);
            assert(a.name==original[j].name);
            assert(a.description==original[j].description);
            assert((Locale::trophy(a.name)==a.name)==(i==0));
            assert((Locale::trophy(a.description)==a.description)==(i==0));
        }
        for(const auto& row:Locale::labels) assert(row[i] && *row[i]);
    }
    assert(old.decode(R"({"entries":[],"settings":{"language":"xx"}})"));
    assert(old.settings.language==0);
    assert(old.decode(R"({"entries":[],"settings":{"language":55}})"));
    assert(old.settings.language==0);
}
