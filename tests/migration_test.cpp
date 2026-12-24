#include "../native/core/world.hpp"
#include "../native/core/starter_villages.hpp"
#include "../native/core/layout_migration.hpp"
#include "../native/items/ledger.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <sstream>
using namespace mmo;
void gear_expand(const World& old,World& next){
    next.gear()=old.gear();
    for(size_t i=1;i<next.people().size();++i){
        auto&a=const_cast<Actor&>(next.people()[i]);auto id=next.owner(a);
        if(!next.gear().inventory(id))assert(next.gear().create_owner(id,int(a.job)));
        next.sync_equipment(a);
    }
    assert(next.use_profile(0,Job::warrior));
}
void exercise(int n){
    World old(n,52,false);assert(old.terrain().landmarks().size()==15&&old.wildlife().living().size()==57);
    assert(old.use_profile(0,Job::warrior));
    for(int i=0;i<80;i++)old.tick();
    World next(1999,52,true);assert(next.terrain().landmarks().size()==21&&next.wildlife().living().size()==633);
    // Construct a legal old position and a legal old route that a newly
    // erected village cottage would block. This is a migration fixture only.
    Vec blocked{},goal;auto c=local(starter_villages[0].site.x,starter_villages[0].site.y);
    for(int y=int(c.y)-26;y<int(c.y)+26&&!blocked.x;++y)for(int x=int(c.x)-31;x<int(c.x)+31;++x){
        Vec q{x+.5,y+.5};
        if(old.terrain().clear(q)&&!next.terrain().clear(q)){blocked=q;break;}
    }
    assert(blocked.x&&safe_village(blocked));
    goal=c;assert(old.terrain().clear(goal)&&next.terrain().clear(goal));
    auto&a=const_cast<Actor&>(old.people()[5]);a.pos=blocked;a.velocity={};a.way=old.terrain().path(blocked,goal);a.cursor=0;a.target=-1;
    a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;a.work_station=0;
    assert(!a.way.empty());
    const auto old_world=old.shared_checkpoint(),old_battle=old.encounter_checkpoint(),old_market=old.market_checkpoint();
    assert(old_world.rfind("SINGLE_SHARED 3",0)==0);
    gear_expand(old,next);
    const auto before=next.shared_checkpoint();
    assert(!next.restore_shared(old_world,false)&&next.shared_checkpoint()==before);
    assert(next.restore_shared(old_world,true)&&next.upgrading_legacy_layout()&&next.legacy_npcs()==size_t(n)&&next.legacy_creatures()==57);
    assert(next.tick_count()==old.tick_count());
    int unchanged=0,repaired=0;
    for(int i=1;i<=n;++i){auto&x=old.people()[i];auto&y=next.people()[i];
        assert(x.id==y.id&&x.job==y.job&&x.level==y.level&&x.xp==y.xp&&x.hp==y.hp&&x.energy==y.energy&&x.gold==y.gold&&x.goods==y.goods);
        assert(next.terrain().clear(y.pos)||next.combat_space(y)!=0);
        if(next.terrain().clear(x.pos)){assert(distance(x.pos,y.pos)<1e-8);++unchanged;}else{assert(distance(x.pos,y.pos)<=8);++repaired;}
    }
    assert(repaired>=1&&unchanged>=n-1);
    assert(next.restore_encounter(old_battle)&&next.restore_market(old_market));
    for(size_t i=0;i<57;++i){
        auto&x=old.wildlife().living()[i];auto&y=next.wildlife().living()[i];
        assert(x.id==y.id&&x.den==y.den&&x.home.x==y.home.x&&x.home.y==y.home.y&&x.pos.x==y.pos.x&&x.pos.y==y.pos.y);
    }
    auto old_fighters=old.fight_units(),new_fighters=next.fight_units();
    std::map<combat::Ref,combat::FighterRead> by;
    for(auto&f:new_fighters)by.emplace(f.ref,f);
    for(auto&f:old_fighters){auto q=by.find(f.ref);assert(q!=by.end()&&q->second.level==f.level&&q->second.hp==f.hp&&q->second.resource==f.resource);}
    next.finish_layout_migration();assert(!next.upgrading_legacy_layout());
    auto modern=next.shared_checkpoint();assert(modern.rfind("SINGLE_SHARED 4",0)==0);
    const auto market=next.market_checkpoint();
    assert(!next.restore_market(old_market)&&next.market_checkpoint()==market);
    World check(1999,52,true);gear_expand(next,check);
    assert(check.restore_shared(modern,false)&&check.shared_checkpoint()==modern);
    assert(check.restore_encounter(next.encounter_checkpoint()));
    assert(check.restore_market(market));
    assert(!check.restore_shared(old_world,false)&&check.shared_checkpoint()==modern);
    std::cout<<"PASS "<<n<<"+57 → 1999+633, exact "<<unchanged<<" old positions; "<<repaired<<" local terrain repairs; all identities, HP, XP, gold, encounter and market preserved; v4 strict roundtrip\n";
}
int main(){exercise(8);exercise(100);}
