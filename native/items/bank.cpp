#include "ledger.hpp"
namespace mmo::items {
Result Ledger::bank_move(OwnerId owner,Inventory&inv,const Request&r,bool allowed){
    if(!allowed)return {Code::forbidden};
    auto it=items_.find(r.item);if(it==items_.end()||it->second.owner!=owner)return {Code::invalid_item};
    auto&v=it->second;const bool deposit=r.action==Action::bank_deposit;
    const auto from=deposit?Location::bag:Location::bank;
    const auto to=deposit?Location::bank:Location::bag;
    if(v.location!=from||r.to<0||r.to>=int(deposit?bank_size:bag_size))return {Code::invalid_slot};
    auto&source=deposit?inv.bag[size_t(r.from)]:inv.bank[size_t(r.from)];
    auto&target=deposit?inv.bank[size_t(r.to)]:inv.bag[size_t(r.to)];
    if(target){
        auto&dest=items_.at(target);
        auto*d=definition(v.definition);
        if(!stack_compatible(v,dest))return {Code::incompatible};
        if(r.qty>d->max_stack-dest.qty)return {Code::full};
        dest.qty+=r.qty;
        if(r.qty==v.qty){source=0;items_.erase(it);}else v.qty-=r.qty;
    }else if(r.qty==v.qty){
        source=0;place(v.id,owner,to,r.to);
    }else{
        if(!issue(owner,v.definition,v.quality,r.qty,v.starter,v.affixes,to,r.to))return {Code::overflow};
        v.qty-=r.qty;
    }
    return {Code::ok};
}
}
