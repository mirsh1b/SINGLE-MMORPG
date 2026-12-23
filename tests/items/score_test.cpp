#include "../../native/items/ledger.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::items;
static bool equip(Ledger&l,OwnerId o,ItemId id,int level){
    auto*d=definition(l.item(id)->definition);
    return bool(l.request(o,l.inventory(o)->job,level,{Action::equip,id,l.item(id)->slot,int(d->slot),1,l.next_serial(o),l.inventory(o)->revision}));
}
int main(){
    Ledger l;auto a=profile(1),b=profile(2),n=npc(7);
    assert(l.create_owner(a,0,false)&&l.create_owner(b,0,false)&&l.create_owner(n,0,false));
    assert(!l.gear_score(a)&&!l.gear_score(b)&&!l.gear_score(n)&&!l.gear_score(999));
    auto common=l.grant(a,def_id(Family::sword,1),Quality::common,1);assert(common&&!l.gear_score(a));
    assert(equip(l,a,common,1));int s=l.gear_score(a);assert(s>0);
    auto fine=l.grant(b,def_id(Family::sword,1),Quality::fine,1);assert(equip(l,b,fine,100)&&l.gear_score(b)>s);
    auto rare=l.grant(a,def_id(Family::sword,1),Quality::rare,1,{{Affix{AffixKind::damage,2},Affix{}}});
    assert(equip(l,a,rare,1)&&l.gear_score(a)>l.gear_score(b));
    auto higher=l.grant(a,def_id(Family::sword,3),Quality::common,1);assert(!equip(l,a,higher,1));
    int rare_score=l.gear_score(a);assert(equip(l,a,higher,25)&&l.gear_score(a)>rare_score);
    auto same=l.grant(n,def_id(Family::sword,3),Quality::common,1);assert(equip(l,n,same,100));
    assert(l.gear_score(n)==l.gear_score(a)); // Different level, same actual equipment.
    auto rev=l.inventory(a)->revision;int before=l.gear_score(a);
    assert(l.gear_score(a)==before&&l.inventory(a)->revision==rev); // read-only
    Request remove{Action::unequip,higher,0,29,1,l.next_serial(a),l.inventory(a)->revision};
    assert(l.request(a,0,100,remove)&&!l.gear_score(a));
    Ledger restored;assert(decode(encode(l),restored)&&restored.gear_score(a)==0&&restored.gear_score(n)==l.gear_score(n));
    std::cout<<"Gear Score depends solely on actual equipped grade/quality/affix, upgrade/unequip and reload: PASS\n";
}
