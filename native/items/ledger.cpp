#include "ledger.hpp"
#include <algorithm>
#include <limits>
#include <set>
namespace mmo::items {
namespace {
constexpr ItemId max_id=uint64_t(std::numeric_limits<int64_t>::max())-1;
bool in_bag(int index){return index>=0&&index<int(bag_size);}
bool in_equip(int index){return index>=0&&index<int(equip_size);}
bool in_bank(int index){return index>=0&&index<int(bank_size);}
int free_slot(const Inventory&i,int skip=-1){
    for(size_t k=0;k<bag_size;++k)if(int(k)!=skip&&!i.bag[k])return int(k);
    return -1;
}
bool same(const Request&a,const Request&b){
    return a.action==b.action&&a.item==b.item&&a.from==b.from&&a.to==b.to&&a.qty==b.qty&&a.serial==b.serial&&a.expected_revision==b.expected_revision;
}
bool food_family(Family f){return f==Family::food||f==Family::hp_tonic||f==Family::mp_tonic;}
}
const Inventory* Ledger::inventory(OwnerId owner)const{
    auto it=owners_.find(owner);return it==owners_.end()?nullptr:&it->second;
}
const Item* Ledger::item(ItemId id)const{
    auto it=items_.find(id);return it==items_.end()?nullptr:&it->second;
}
void Ledger::place(ItemId id,OwnerId owner,Location loc,int slot){
    auto&i=owners_.at(owner);auto&v=items_.at(id);
    v.owner=owner;v.location=loc;v.slot=slot;v.escrow_listing=0;
    if(loc==Location::bag)i.bag[size_t(slot)]=id;else if(loc==Location::bank)i.bank[size_t(slot)]=id;else i.equipped[size_t(slot)]=id;
}
ItemId Ledger::issue(OwnerId owner,DefinitionId def,Quality q,int qty,bool starter,
                     std::array<Affix,2> affixes,Location loc,int slot){
    auto it=owners_.find(owner);
    if(it==owners_.end()||next_id_>max_id)return 0;
    auto&inv=it->second;
    if(loc==Location::bag){if(!in_bag(slot)||inv.bag[size_t(slot)])return 0;}
    else if(loc==Location::equipped){if(!in_equip(slot)||inv.equipped[size_t(slot)])return 0;}
    else if(loc==Location::bank){if(!in_bank(slot)||inv.bank[size_t(slot)])return 0;}
    else return 0;
    Item v{next_id_,def,q,qty,starter,affixes,owner,loc,slot};
    if(!valid_item(v))return 0;
    if(!items_.emplace(v.id,v).second)return 0;
    ++next_id_;place(v.id,owner,loc,slot);return v.id;
}
bool Ledger::create_owner(OwnerId owner,int job,bool starter){
    if(!valid_owner(owner)||job<0||job>3||owners_.count(owner)||(starter&&next_id_>=max_id))return false;
    Inventory inv;inv.job=job;inv.revision=1;owners_.emplace(owner,inv);
    if(starter){
        const auto w=job==3?Family::greatsword:Family(int(Family::sword)+job);
        auto a=issue(owner,def_id(w,1),Quality::common,1,true,{},Location::equipped,int(EquipSlot::main_hand));
        auto b=issue(owner,def_id(Family::body,1,job),Quality::common,1,true,{},Location::equipped,int(EquipSlot::body));
        if(!a||!b){if(a)items_.erase(a);if(b)items_.erase(b);owners_.erase(owner);return false;}
    }
    return true;
}
uint64_t Ledger::next_serial(OwnerId owner)const{
    const auto*i=inventory(owner);
    return !i||i->last.serial>=max_id?0:i->last.serial+1;
}
ItemId Ledger::weapon_id(OwnerId owner)const{
    auto*i=inventory(owner);return i?i->equipped[size_t(EquipSlot::main_hand)]:0;
}
Family Ledger::weapon(OwnerId owner)const{
    auto*i=item(weapon_id(owner));return i?definition(i->definition)->family:Family::sword;
}
Bonuses Ledger::equipment_stats(OwnerId owner)const{
    Bonuses b;
    if(auto*i=inventory(owner))for(auto id:i->equipped)if(auto*v=item(id))b+=bonuses(*v);
    return b;
}
bool Ledger::can_grant(OwnerId owner,DefinitionId def,Quality q,int qty,std::array<Affix,2> affixes)const{
    const auto*inv=inventory(owner);
    Item candidate{0,def,q,qty,false,affixes,owner,Location::bag,-1};
    if(!inv||inv->revision==UINT64_MAX||!valid_item(candidate))return false;
    auto*d=definition(def);
    for(auto id:inv->bag)if(auto*v=item(id))if(stack_compatible(candidate,*v)&&qty<=d->max_stack-v->qty)return true;
    return next_id_<=max_id&&free_slot(*inv)>=0;
}
ItemId Ledger::grant(OwnerId owner,DefinitionId def,Quality q,int qty,std::array<Affix,2> affixes){
    if(!can_grant(owner,def,q,qty,affixes))return 0;
    auto&inv=owners_.at(owner);
    Item candidate{0,def,q,qty,false,affixes,owner,Location::bag,-1};
    auto*d=definition(def);
    for(auto id:inv.bag)if(id){
        auto&v=items_.at(id);
        if(stack_compatible(candidate,v)&&qty<=d->max_stack-v.qty){
            v.qty+=qty;++inv.revision;return id;
        }
    }
    auto id=issue(owner,def,q,qty,false,affixes,Location::bag,free_slot(inv));
    if(id)++inv.revision;
    return id;
}
bool Ledger::can_grant_many(OwnerId owner,DefinitionId def,Quality q,int total,std::array<Affix,2> affixes)const{
    const auto*inv=inventory(owner);
    Item candidate{0,def,q,1,false,affixes,owner,Location::bag,-1};
    if(!inv||!total||total<0||inv->revision==UINT64_MAX||!valid_item(candidate))return false;
    auto*d=definition(def);
    int available=0,free=0;
    for(auto id:inv->bag){
        if(!id){++free;continue;}
        auto*v=item(id);if(v&&stack_compatible(candidate,*v))available+=d->max_stack-v->qty;
    }
    const int64_t deficit=std::max<int64_t>(0,int64_t(total)-available);
    const int64_t stacks=(deficit+d->max_stack-1)/d->max_stack;
    return stacks<=free&&uint64_t(stacks)<=max_id+1-next_id_;
}
bool Ledger::grant_many(OwnerId owner,DefinitionId def,Quality q,int total,std::array<Affix,2> affixes){
    if(!can_grant_many(owner,def,q,total,affixes))return false;
    auto&inv=owners_.at(owner);auto*d=definition(def);
    Item candidate{0,def,q,1,false,affixes,owner,Location::bag,-1};
    // Preflight determines exact room/IDs. The single simulation thread cannot
    // change the bag between preflight and commit.
    for(auto id:inv.bag)if(id&&total){
        auto&v=items_.at(id);if(!stack_compatible(candidate,v))continue;
        int n=std::min(total,d->max_stack-v.qty);v.qty+=n;total-=n;
    }
    while(total){int n=std::min(total,d->max_stack);if(!issue(owner,def,q,n,false,affixes,Location::bag,free_slot(inv)))return false;total-=n;}
    ++inv.revision;return true;
}
bool Ledger::transfer(OwnerId from,OwnerId to,ItemId id,int qty){
    auto f=owners_.find(from),t=owners_.find(to);auto it=items_.find(id);
    if(from==to||f==owners_.end()||t==owners_.end()||it==items_.end()||
       f->second.revision==UINT64_MAX||t->second.revision==UINT64_MAX)return false;
    auto&v=it->second;
    if(v.owner!=from||v.location!=Location::bag||v.starter||qty<1||qty>v.qty)return false;
    const int at=free_slot(t->second);if(at<0)return false;
    if(qty==v.qty){
        f->second.bag[size_t(v.slot)]=0;place(id,to,Location::bag,at);
    }else{
        auto n=issue(to,v.definition,v.quality,qty,false,v.affixes,Location::bag,at);
        if(!n)return false;
        v.qty-=qty;
    }
    ++f->second.revision;++t->second.revision;return true;
}
Result Ledger::request(OwnerId owner,int job,int level,const Request&r,bool battle,bool use_allowed,bool bank_allowed){
    auto it=owners_.find(owner);
    if(it==owners_.end()||job!=it->second.job||level<1)return {Code::invalid_owner};
    auto&inv=it->second;
    if(r.serial&&r.serial==inv.last.serial)
        return same(r,inv.last)?Result{inv.last_code,true,inv.revision,inv.last_consumed}:Result{Code::stale,false,inv.revision};
    if(!r.serial||r.serial!=next_serial(owner)||r.expected_revision!=inv.revision||int(r.action)>int(Action::bank_withdraw))
        return {Code::stale,false,inv.revision};
    if(inv.revision==UINT64_MAX)return {Code::overflow,false,inv.revision};
    auto out=apply(owner,inv,job,level,r,battle,use_allowed,bank_allowed);
    if(out)++inv.revision;
    inv.last=r;inv.last_code=out.code;inv.last_consumed=out.consumed;out.revision=inv.revision;
    return out;
}
Result Ledger::apply(OwnerId owner,Inventory&inv,int job,int level,const Request&r,bool battle,bool use_allowed,bool bank_allowed){
    auto it=items_.find(r.item);
    if(it==items_.end()||it->second.owner!=owner)return {Code::invalid_item};
    auto&v=it->second;auto*d=definition(v.definition);
    if(r.qty<1||r.qty>v.qty)return {Code::invalid_quantity};
    if(v.location==Location::bag){if(!in_bag(r.from)||v.slot!=r.from||inv.bag[size_t(r.from)]!=v.id)return {Code::invalid_slot};}
    else if(v.location==Location::equipped){
        if(!in_equip(r.from)||v.slot!=r.from||inv.equipped[size_t(r.from)]!=v.id)return {Code::invalid_slot};
    }else if(v.location==Location::bank){
        if(!in_bank(r.from)||v.slot!=r.from||inv.bank[size_t(r.from)]!=v.id)return {Code::invalid_slot};
    }else return {Code::invalid_slot};
    switch(r.action){
        case Action::move:{
            if(v.location!=Location::bag||!in_bag(r.to)||r.to==r.from)return {Code::invalid_slot};
            if(r.qty!=v.qty)return {Code::invalid_quantity};
            const ItemId other=inv.bag[size_t(r.to)];
            if(other&&stack_compatible(v,items_.at(other))){
                auto&target=items_.at(other);
                if(v.qty>d->max_stack-target.qty)return {Code::full};
                target.qty+=v.qty;inv.bag[size_t(r.from)]=0;items_.erase(it);
            }else{
                inv.bag[size_t(r.from)]=other;
                if(other)place(other,owner,Location::bag,r.from);
                place(v.id,owner,Location::bag,r.to);
            }
            return {Code::ok};
        }
        case Action::split:{
            if(v.location!=Location::bag||!in_bag(r.to)||r.to==r.from)return {Code::invalid_slot};
            if(r.qty>=v.qty||d->max_stack<=1)return {Code::invalid_quantity};
            if(inv.bag[size_t(r.to)])return {Code::full};
            if(!issue(owner,v.definition,v.quality,r.qty,v.starter,v.affixes,Location::bag,r.to))return {Code::overflow};
            v.qty-=r.qty;return {Code::ok};
        }
        case Action::equip:{
            if(battle)return {Code::in_combat};
            if(v.location!=Location::bag||!in_equip(r.to)||d->slot!=EquipSlot(r.to)||r.qty!=1)return {Code::invalid_slot};
            if(!class_ok(*d,job,level))return {Code::incompatible};
            const auto main=inv.equipped[size_t(EquipSlot::main_hand)],off=inv.equipped[size_t(EquipSlot::off_hand)];
            if(d->slot==EquipSlot::off_hand&&(!main||definition(items_.at(main).definition)->two_handed))return {Code::incompatible};
            const ItemId old=inv.equipped[size_t(r.to)];
            int second=-1;
            if(d->slot==EquipSlot::main_hand&&d->two_handed&&off){
                second=old?free_slot(inv):r.from;
                if(second<0)return {Code::full};
            }
            inv.bag[size_t(r.from)]=0;
            if(old)place(old,owner,Location::bag,r.from);
            if(second>=0){inv.equipped[size_t(EquipSlot::off_hand)]=0;place(off,owner,Location::bag,second);}
            place(v.id,owner,Location::equipped,r.to);return {Code::ok};
        }
        case Action::unequip:{
            if(battle)return {Code::in_combat};
            if(v.location!=Location::equipped||!in_bag(r.to)||r.qty!=1)return {Code::invalid_slot};
            if(inv.bag[size_t(r.to)])return {Code::full};
            const ItemId off=inv.equipped[size_t(EquipSlot::off_hand)];
            int second=-1;
            if(v.slot==int(EquipSlot::main_hand)&&off){
                second=free_slot(inv,r.to);if(second<0)return {Code::full};
            }
            inv.equipped[size_t(r.from)]=0;
            if(second>=0){inv.equipped[size_t(EquipSlot::off_hand)]=0;place(off,owner,Location::bag,second);}
            place(v.id,owner,Location::bag,r.to);return {Code::ok};
        }
        case Action::bank_deposit:case Action::bank_withdraw:
            if(battle)return {Code::in_combat};
            return bank_move(owner,inv,r,bank_allowed);
        case Action::use:{
            if(v.location!=Location::bag||!food_family(d->family)||r.qty!=1||!use_allowed)return {Code::unavailable};
            if(!class_ok(*d,job,level))return {Code::incompatible};
            auto family=d->family;
            if(--v.qty==0){inv.bag[size_t(r.from)]=0;items_.erase(it);}
            return {Code::ok,false,0,family};
        }
    }
    return {Code::unavailable};
}
bool Ledger::valid()const{
    if(!next_id_||next_id_>max_id+1)return false;
    std::set<ItemId> seen;
    for(const auto&[owner,inv]:owners_){
        if(!valid_owner(owner)||inv.job<0||inv.job>3||!inv.revision||inv.last.serial>max_id)return false;
        for(size_t i=0;i<bag_size;++i)if(auto id=inv.bag[i]){
            auto*v=item(id);if(!v||v->owner!=owner||v->location!=Location::bag||v->slot!=int(i)||!seen.insert(id).second)return false;
        }
        for(size_t i=0;i<equip_size;++i)if(auto id=inv.equipped[i]){
            auto*v=item(id);
            if(!v||v->owner!=owner||v->location!=Location::equipped||v->slot!=int(i)||v->qty!=1||!seen.insert(id).second)return false;
            auto*d=definition(v->definition);
            if(!d||d->slot!=EquipSlot(i)||(d->required_class>=0&&d->required_class!=inv.job))return false;
        }
        for(size_t i=0;i<bank_size;++i)if(auto id=inv.bank[i]){
            auto*v=item(id);if(!v||v->owner!=owner||v->location!=Location::bank||v->slot!=int(i)||!seen.insert(id).second)return false;
        }
        const auto main=inv.equipped[size_t(EquipSlot::main_hand)];
        if(inv.equipped[size_t(EquipSlot::off_hand)]&&(!main||definition(items_.at(main).definition)->two_handed))return false;
    }
    std::map<OwnerId,int> escrow_counts;
    for(const auto&[listing,id]:escrow_){
        auto*v=item(id);
        if(!listing||!v||!inventory(v->owner)||v->location!=Location::escrow||v->slot!=-1||
           v->starter||v->escrow_listing!=listing||!seen.insert(id).second||++escrow_counts[v->owner]>20)return false;
    }
    if(seen.size()!=items_.size())return false;
    for(const auto&[id,v]:items_)if(!id||id>=next_id_||id!=v.id||!valid_item(v)||(v.location!=Location::escrow&&v.escrow_listing))return false;
    return true;
}
}
