extends "res://scripts/inventory/item_cell.gd"
## Correct absolute bag/bank addresses, including second page.
var transfer_allowed:=false
func address()->Dictionary:
	return {"zone":zone,"slot":index}
func _get_drag_data(p:Vector2)->Variant:
	if not transfer_allowed:return null
	return super._get_drag_data(p)
func _can_drop_data(_p:Vector2,data:Variant)->bool:
	return transfer_allowed and data is Dictionary and data.has("source") and data.has("item") and data.source.get("zone","") in ["bag","bank"] and data.source.zone!=zone and zone in ["bag","bank"]
