#include "../../native/items/ledger.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <set>
using namespace mmo::items;
static Request req(const Ledger&l,OwnerId o,Action a,ItemId id,int from,int to,int qty=1){
    return {a,id,from,to,qty,l.next_serial(o),l.inventory(o)->revision};
}
static Result do_it(Ledger&l,OwnerId o,Action a,ItemId id,int from,int to,int qty=1,int level=1,bool battle=false,bool use=false){
    return l.request(o,l.inventory(o)->job,level,req(l,o,a,id,from,to,qty),battle,use);
}
static std::string replace(std::string s,std::string_view old,std::string_view value){
    auto p=s.find(old);assert(p!=std::string::npos);s.replace(p,old.size(),value);return s;
}
static void bad_blob(Ledger&l,std::string s){
    auto prior=encode(l);assert(!decode(s,l));assert(encode(l)==prior);
}
int main(){
    Ledger l;auto a=profile(0),b=profile(1),c=npc(7);
    assert(a!=b&&a!=c&&npc(1)==0&&!l.create_owner(1,0));
    assert(l.create_owner(a,0)&&l.create_owner(b,1)&&l.create_owner(c,2));
    assert(!l.create_owner(a,0)&&l.items().size()==6);
    auto basic=l.weapon_id(a);assert(l.item(basic)->starter&&l.weapon(a)==Family::sword);
    assert(l.equipment_stats(a).damage>0&&l.equipment_stats(a).armor>0);
    auto blade=l.grant(a,def_id(Family::sword,1),Quality::rare,1,std::array<Affix,2>{Affix{AffixKind::damage,2},Affix{}});
    assert(blade&&l.item(blade)->slot==0);
    auto r=req(l,a,Action::equip,blade,0,int(EquipSlot::main_hand));
    assert(l.request(a,0,1,r));assert(l.weapon_id(a)==blade&&l.inventory(a)->bag[0]==basic&&l.equipment_stats(a).damage>=5);
    auto again=l.request(a,0,1,r);assert(again&&again.replay&&l.weapon_id(a)==blade);
    auto altered=r;altered.to=1;assert(l.request(a,0,1,altered).code==Code::stale);
    assert(!l.transfer(a,b,basic,1));
    auto shield=l.grant(a,def_id(Family::shield,1),Quality::common,1);assert(shield);
    assert(do_it(l,a,Action::equip,shield,l.item(shield)->slot,int(EquipSlot::off_hand)));
    auto higher=l.grant(a,def_id(Family::sword,3),Quality::common,1);
    assert(do_it(l,a,Action::equip,higher,l.item(higher)->slot,0).code==Code::incompatible);
    assert(do_it(l,a,Action::equip,higher,l.item(higher)->slot,0,1,25,true).code==Code::in_combat);
    assert(do_it(l,a,Action::equip,higher,l.item(higher)->slot,0,1,25));
    auto bow=l.grant(b,def_id(Family::bow,1),Quality::fine,1);
    assert(do_it(l,b,Action::equip,bow,l.item(bow)->slot,0));
    assert(!l.transfer(b,a,bow,1)); // equipped
    auto wrong=l.grant(a,def_id(Family::staff,1),Quality::common,1);
    assert(do_it(l,a,Action::equip,wrong,l.item(wrong)->slot,0).code==Code::incompatible);
    auto food=l.grant(a,def_id(Family::food,1),Quality::common,20);assert(food);
    int src=l.item(food)->slot;
    int dst=29;assert(do_it(l,a,Action::split,food,src,dst,7));
    auto split=l.inventory(a)->bag[29];assert(split!=food&&l.item(food)->qty==13&&l.item(split)->qty==7);
    assert(do_it(l,a,Action::move,split,dst,src,7));assert(!l.item(split)&&l.item(food)->qty==20);
    assert(do_it(l,a,Action::use,food,src,-1).code==Code::unavailable);
    auto use=req(l,a,Action::use,food,src,-1);
    auto used=l.request(a,0,1,use,false,true);assert(used&&used.consumed==Family::food&&l.item(food)->qty==19);
    assert(l.request(a,0,1,use,false,true).replay&&l.item(food)->qty==19);
    assert(l.transfer(a,c,food,5)&&l.item(food)->qty==14);
    auto item_c=l.inventory(c)->bag[0];assert(item_c!=food&&l.item(item_c)->qty==5);
    assert(l.transfer(c,b,item_c,5)&&l.item(item_c)->owner==b);
    // Complete the bag. Unequip main+shield needs two vacant cells; no partial change.
    for(;;){auto x=l.grant(a,def_id(Family::ore,1),Quality::common,50);if(!x)break;}
    assert(l.inventory(a)->equipped[0]==higher&&l.inventory(a)->equipped[1]==shield);
    assert(do_it(l,a,Action::unequip,higher,0,29).code==Code::full);
    assert(l.inventory(a)->equipped[0]==higher&&l.inventory(a)->equipped[1]==shield);
    ItemId sell=l.inventory(a)->bag[29];assert(l.transfer(a,b,sell,l.item(sell)->qty));
    assert(do_it(l,a,Action::unequip,higher,0,29).code==Code::full);
    assert(l.inventory(a)->equipped[0]==higher&&l.inventory(a)->equipped[1]==shield);
    sell=l.inventory(a)->bag[28];assert(l.transfer(a,b,sell,l.item(sell)->qty));
    assert(do_it(l,a,Action::unequip,higher,0,29));
    assert(l.inventory(a)->equipped[0]==0&&l.inventory(a)->equipped[1]==0&&l.inventory(a)->bag[29]==higher);
    assert(l.valid());
    const auto checkpoint=encode(l);Ledger loaded;
    assert(decode(checkpoint,loaded)&&encode(loaded)==checkpoint);
    // Migrate I001 v1 rows (no escrow field).
    std::string legacy=replace(checkpoint,"SINGLE_ITEMS 3","SINGLE_ITEMS 1");
    size_t i=legacy.find('\n',legacy.find("ITEMS ",legacy.find("OWNERS ")))+1;
    while(legacy.compare(i,3,"END")!=0){
        size_t end=legacy.find('\n',i);assert(end!=std::string::npos);
        size_t field=legacy.rfind(' ',end);assert(field>=i);
        legacy.erase(field,end-field);i=field+1;
    }
    assert(decode(legacy,loaded)&&encode(loaded)==checkpoint);
    assert(decode(replace(checkpoint,"SINGLE_ITEMS 3","SINGLE_ITEMS 2"),loaded)&&encode(loaded)==checkpoint);
    assert(loaded.item(item_c)->owner==b&&loaded.inventory(c)->bag[0]==0);
    auto receipt=l.inventory(a)->last;
    assert(loaded.request(a,0,25,receipt).replay);
    bad_blob(loaded,replace(checkpoint,"SINGLE_ITEMS 3","SINGLE_ITEMS 7"));
    bad_blob(loaded,checkpoint+"TRAILER");
    bad_blob(loaded,checkpoint.substr(0,checkpoint.size()-4));
    bad_blob(loaded,replace(checkpoint,"NEXT ","NEXT -"));
    assert(decode("",loaded)&&loaded.items().empty()&&loaded.owners().empty());
    // Deterministic random invalid/move/split commands, item owner/qty invariant.
    Ledger fuzz;for(int i=0;i<5;++i)assert(fuzz.create_owner(profile(i),i%3));
    for(int i=0;i<100;++i){auto who=npc(uint32_t(i+2));assert(fuzz.create_owner(who,i%3));assert(fuzz.grant(who,def_id(Family::wood,1),Quality::common,50));}
    std::mt19937 rng(52);int accepted=0;
    for(int n=0;n<100000;++n){
        auto o=npc(2+rng()%100);int from=int(rng()%30),to=int(rng()%30);
        auto id=fuzz.inventory(o)->bag[size_t(from)];
        auto result=do_it(fuzz,o,Action(rng()%2),id,from,to,1);
        accepted+=bool(result);
        if(n%1000==0)assert(fuzz.valid());
    }
    assert(fuzz.valid()&&accepted>0);
    int material=0;for(auto&[id,v]:fuzz.items())if(v.definition==def_id(Family::wood,1))material+=v.qty;
    assert(material==5000);
    assert(decode(encode(fuzz),loaded)&&encode(loaded)==encode(fuzz));
    std::cout<<"100 NPC, five isolated profiles, ownership/equip/split/replay/codec/100000 randomized commands: PASS, accepted="<<accepted<<"\n";
}
