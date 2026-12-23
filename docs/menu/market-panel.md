# Fixed-price market UI adapter
 
Godot Control, separate from ordinary inventory and bank. setup(snapshot,false)
or present(snapshot), show_error(message), acknowledge(snapshot) after an
explicit native response, closed / action_requested(action,payload).
No market state, ownership or gold mutation in GDScript. Main owns opening
at the physical market, eligibility and native escrow logic.
 
Snapshot: marketId, marketName (optional), marketAllowed, gold, revision
(inventory revision), listings array, bag[30] from authoritative inventory,
optional currentTick and maxUnitPrice. Listing row fields listingId,
sellerOwnerId, sellerName, instanceId (actual escrow), item (same inventory
metadata), unitPrice, originalQty, remainingQty, postedTick, expiresTick,
listingRevision, state 0 active/1 sold/2 cancelled/3 expired/4 claimed, isMine.
Only active non-own remaining listings in Buy; My lots displays actual own
states. Search and filters purely presentation. Real price, quantity, expiry
when native tick supplied; no fee UI or fake sellers. A missing bag means
there are no available listing candidates; equipped/bank data not accepted.
 
Actions as M1:
- list {instanceId,qty,unitPrice,ttl,expectedRevision}, TTL chosen from
  3000/9000/18000/36000 native ticks (5/15/30/60 minutes). Backend validates.
- buy {listingId,instanceId,qty,unitPrice,listingRevision,expectedRevision}
- cancel/claim {listingId,listingRevision,expectedRevision}
 
User drafts preserved across periodic currentTick-only updates, new
authoritative data preserves selected own instance and clamps quantity.
Waiting does not resolve just because time passes; explicit ack, structural
authority update or show_error ends request wait. No local optimistic
deduction, escrow, ownership, or reward. Buttons disabled unless real
marketAllowed. Reuses original inventory art and helper controls.
 
Headless and actual OpenGL Godot fixture tests verify filter, real listing
order, exact revisions for all 4 actions, no local mutation, no action
without access, periodic tick preserving listing draft. Screenshots are
clearly marked fixtures, not a confirmed market transaction.
