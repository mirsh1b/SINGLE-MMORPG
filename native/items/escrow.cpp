#include "ledger.hpp"
#include <limits>
namespace mmo::items {
namespace {
constexpr ItemId max_id=uint64_t(std::numeric_limits<int64_t>::max())-1;
}
const Item* Ledger::escrow_item(uint64_t listing)const{
    auto it=escrow_.find(listing);return it==escrow_.end()?nullptr:item(it->second);
}
ItemId Ledger::move_to_escrow(OwnerId owner,ItemId id,int qty,uint64_t listing){
    auto inv=owners_.find(owner);auto src=items_.find(id);
    if(!listing||escrow_.count(listing)||inv==owners_.end()||src==items_.end()||
       inv->second.revision==UINT64_MAX)return 0;
    auto&v=src->second;
    if(v.owner!=owner||v.location!=Location::bag||v.starter||qty<1||qty>v.qty)return 0;
    uint64_t held=0;for(auto&[key,other]:escrow_)if(items_.at(other).owner==owner)++held;
    if(held>=20)return 0;
    if(qty==v.qty){
        if(!escrow_.emplace(listing,id).second)return 0;
        inv->second.bag[size_t(v.slot)]=0;v.location=Location::escrow;v.slot=-1;v.escrow_listing=listing;
    }else{
        if(next_id_>max_id)return 0;
        Item copy=v;id=next_id_;copy.id=id;copy.qty=qty;copy.location=Location::escrow;copy.slot=-1;copy.escrow_listing=listing;
        if(!items_.emplace(id,copy).second)return 0;
        if(!escrow_.emplace(listing,id).second){items_.erase(id);return 0;}
        ++next_id_;v.qty-=qty;
    }
    ++inv->second.revision;return id;
}
ItemId Ledger::take_escrow(uint64_t listing,OwnerId recipient,int qty){
    auto held=escrow_.find(listing);auto dst=owners_.find(recipient);
    if(held==escrow_.end()||dst==owners_.end()||dst->second.revision==UINT64_MAX)return 0;
    auto src=items_.find(held->second);
    if(src==items_.end()||qty<1||qty>src->second.qty)return 0;
    auto&v=src->second;auto&original=owners_.at(v.owner);
    if(original.revision==UINT64_MAX)return 0;
    auto*d=definition(v.definition);
    ItemId result=0;
    for(auto id:dst->second.bag)if(id){
        const auto&other=items_.at(id);
        if(stack_compatible(v,other)&&qty<=d->max_stack-other.qty){result=id;break;}
    }
    bool complete=qty==v.qty;
    if(result){
        items_.at(result).qty+=qty;
        if(complete){escrow_.erase(held);items_.erase(src);}else v.qty-=qty;
    }else{
        int slot=-1;for(size_t i=0;i<bag_size;++i)if(!dst->second.bag[i]){slot=int(i);break;}
        if(slot<0)return 0;
        if(complete){
            result=v.id;escrow_.erase(held);place(result,recipient,Location::bag,slot);
        }else{
            result=issue(recipient,v.definition,v.quality,qty,false,v.affixes,Location::bag,slot);
            if(!result)return 0;
            v.qty-=qty;
        }
    }
    if(&original!=&dst->second)++original.revision;
    ++dst->second.revision;return result;
}
}
