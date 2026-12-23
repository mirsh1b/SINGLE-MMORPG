#include "compat.hpp"
#include "../core/world.hpp"
#include <limits>
namespace mmo::items {
namespace {
bool owner_matches(OwnerId owner,const Actor&a){
    return a.id==1?(owner>profile_base&&owner<=profile_base+5):npc(a.id)==owner&&owner;
}
}
int count_family(const Ledger&items,OwnerId owner,Family f){
    int total=0;if(auto*inv=items.inventory(owner))for(auto id:inv->bag)
        if(auto*v=items.item(id))if(definition(v->definition)->family==f)total+=v->qty;
    return total;
}
bool migrate_legacy(Ledger&items,services::Ledger&service,Actor&a,OwnerId owner){
    if(!owner_matches(owner,a)||!items.inventory(owner)||a.goods<0)return false;
    int food=service.account(a.id).food,goods=a.goods;
    if(food<0)return false;
    if(!food&&!goods)return true;
    Ledger staged=items;
    if(food&&!staged.grant_many(owner,def_id(Family::food,1),Quality::common,food))return false;
    if(goods&&!staged.grant_many(owner,def_id(Family::legacy_material,1),Quality::common,goods))return false;
    items=std::move(staged);service.extract_food(a.id);a.goods=0;return true;
}
services::Result buy_food(Ledger&items,services::Ledger&service,Actor&a,Actor*staff,
                          OwnerId owner,const services::Request&r,uint64_t tick){
    using services::Code;
    if(r.action!=services::Action::buy_food||!owner_matches(owner,a)||!items.inventory(owner))return {Code::invalid_actor};
    const int food=service.account(a.id).food;
    bool space=r.amount>0&&food>=0&&r.amount<=std::numeric_limits<int>::max()-food&&
               items.can_grant_many(owner,def_id(Family::food,1),Quality::common,food+r.amount);
    // Stage staff/account/funds first. No side effects on the live service on
    // an unexpected item failure. Passing a==staff still fails the native guard.
    auto staged=service;Actor customer=a;Actor employee;Actor*seller=nullptr;
    if(staff==&a)seller=&customer;
    else if(staff){employee=*staff;seller=&employee;}
    auto result=staged.execute(customer,seller,r,tick,space);
    if(result.replay)return result;
    if(!result){service=std::move(staged);return result;}
    const int qty=staged.account(a.id).food;
    if(qty<=0||!items.grant_many(owner,def_id(Family::food,1),Quality::common,qty))return {Code::full};
    staged.extract_food(a.id);
    a.gold=customer.gold;if(staff&&staff!=&a)staff->gold=employee.gold;
    service=std::move(staged);return result;
}
}
