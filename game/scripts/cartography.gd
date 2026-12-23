extends RefCounted
## Reversible, piecewise affine atlas projection. Native simulation coordinates
## are never read from pixels. Both directions use the same triangle mesh.
const WORLD := Vector2(288,192)
const SHEET := Vector2(1672,941)
const WORLD_POINTS := [
	Vector2(0,0), Vector2(288,0), Vector2(288,192), Vector2(0,192),
	Vector2(50.5,91.5), Vector2(105.5,96.5), Vector2(133.5,34.5),
	Vector2(181.5,96.5), Vector2(218.5,139.5), Vector2(126.5,157.5),
	Vector2(144.5,96.5), Vector2(219.5,47.5),
]
const ART_POINTS := [
	Vector2(0,0), Vector2(1672,0), Vector2(1672,941), Vector2(0,941),
	Vector2(124,448), Vector2(635,446), Vector2(561,162),
	Vector2(1005,436), Vector2(1390,715), Vector2(708,767),
	Vector2(809,484), Vector2(1470,218),
]
var triangles := PackedInt32Array()
func _init() -> void:
	triangles = Geometry2D.triangulate_delaunay(PackedVector2Array(WORLD_POINTS))

func _convert(p:Vector2,src:Array,dst:Array) -> Vector2:
	for i in range(0,triangles.size(),3):
		var a:=triangles[i]
		var b:=triangles[i+1]
		var c:=triangles[i+2]
		var ab:Vector2=src[b]-src[a]
		var ac:Vector2=src[c]-src[a]
		var d:Vector2=p-src[a]
		var det:=ab.cross(ac)
		var u:=d.cross(ac)/det
		var v:=ab.cross(d)/det
		if u>=-0.00005 and v>=-0.00005 and u+v<=1.00005:
			return dst[a]+(dst[b]-dst[a])*u+(dst[c]-dst[a])*v
	return Vector2.INF

func project(macro:Vector2) -> Vector2:
	return _convert(macro.clamp(Vector2.ZERO,WORLD),WORLD_POINTS,ART_POINTS)
func unproject(chart:Vector2) -> Vector2:
	return _convert(chart.clamp(Vector2.ZERO,SHEET),ART_POINTS,WORLD_POINTS)
