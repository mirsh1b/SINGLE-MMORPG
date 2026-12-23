#include "../../native/items/market.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::items;
static Request req(const Ledger&l,OwnerId owner,Action a,ItemId id,int from,int to,int qty=1){
    return {a,id,from,to,qty,l.next_serial(owner),l.inventory(owner)->revision};
}
static Result bank(Ledger&l,OwnerId owner,Action a,ItemId id,int from,int to,int qty=1,bool access=true,bool combat=false){
    return l.request(owner,l.inventory(owner)->job,1,req(l,owner,a,id,from,to,qty),combat,false,access);
}
int main(){
    auto a=profile(1),b=profile(2),n=npc(9);
    Ledger l;assert(l.create_owner(a,0)&&l.create_owner(b,1)&&l.create_owner(n,0));
    auto food=l.grant(a,def_id(Family::food,1),Quality::common,20);
    assert(bank(l,a,Action::bank_deposit,food,0,0,7,false).code==Code::forbidden);
    assert(bank(l,a,Action::bank_deposit,food,0,0,7,true,true).code==Code::in_combat);
    auto r=req(l,a,Action::bank_deposit,food,0,0,7);
    assert(l.request(a,0,1,r,false,false,true));auto stored=l.inventory(a)->bank[0];
    assert(stored!=food&&l.item(stored)->qty==7&&l.item(food)->qty==13);
    assert(l.request(a,0,1,r,false,false,true).replay&&l.item(food)->qty==13);
    assert(!l.transfer(a,b,stored,1));assert(!l.move_to_escrow(a,stored,1,1));
    assert(bank(l,b,Action::bank_withdraw,stored,0,0).code==Code::invalid_item);
    assert(bank(l,a,Action::bank_withdraw,stored,0,0,3));
    assert(l.item(food)->qty==16&&l.item(stored)->qty==4);
    assert(bank(l,a,Action::bank_withdraw,stored,0,1,4));
    assert(l.inventory(a)->bank[0]==0&&l.inventory(a)->bag[1]==stored&&l.item(stored)->owner==a);
    // Whole item retains instance identity; NPC has identical bank permissions.
    auto staff=l.grant(n,def_id(Family::sword,1),Quality::common,1);
    assert(bank(l,n,Action::bank_deposit,staff,0,59));assert(l.inventory(n)->bank[59]==staff);
    assert(bank(l,n,Action::bank_withdraw,staff,59,0));assert(l.inventory(n)->bag[0]==staff);
    // Fill 60 real bank slots, then 30 bag slots. No invisible capacity or swaps.
    for(int i=0;i<60;++i){
        auto item=l.grant(a,def_id(Family::ore,1),Quality::common,50);assert(item);
        assert(bank(l,a,Action::bank_deposit,item,l.item(item)->slot,i,50));
    }
    auto rare=l.grant(a,def_id(Family::amulet,1),Quality::rare,1,{{Affix{AffixKind::hp,3},Affix{}}});assert(rare);
    assert(bank(l,a,Action::bank_deposit,rare,l.item(rare)->slot,0).code==Code::incompatible);
    while(l.grant(a,def_id(Family::wood,1),Quality::common,50)){}
    auto old=l.inventory(a)->bank[0];
    assert(bank(l,a,Action::bank_withdraw,old,0,29,50).code==Code::incompatible&&l.item(old)->location==Location::bank);
    auto discard=l.inventory(a)->bag[29];assert(l.transfer(a,b,discard,l.item(discard)->qty));
    assert(bank(l,a,Action::bank_withdraw,old,0,29,50));
    assert(l.inventory(a)->bag[29]==old&&l.inventory(a)->bank[0]==0);
    // Save/reload retains *personal* bank slots; escrow and bank are disjoint.
    auto checkpoint=encode(l);Ledger loaded;assert(decode(checkpoint,loaded)&&encode(loaded)==checkpoint);
    assert(loaded.inventory(a)->bank[59]&&loaded.inventory(b)->bank[59]==0&&loaded.inventory(n)->bank[59]==0);
    assert(loaded.valid());
    std::cout<<"60 personal bank slots, authentic permission, partial/whole ID move, full/foreign refusal, replay, v3 reload: PASS\n";
}
