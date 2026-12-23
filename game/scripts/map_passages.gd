extends RefCounted
## Discover connected bridge deck cells from the actual coarse terrain. The
## centers are kept in macro space until presentation knows its physical scale.
static func find_bridges(tiles:PackedByteArray)->Array:
	var remaining:Dictionary={}
	for i in tiles.size():
		if tiles[i]==7:remaining[i]=true
	var result:Array=[]
	while not remaining.is_empty():
		var start:int=remaining.keys()[0]
		var open:Array[int]=[start]
		var cells:Array[Vector2i]=[]
		var mean:=Vector2.ZERO
		remaining.erase(start)
		while not open.is_empty():
			var n:int=open.pop_back()
			var xy:=Vector2i(n%288,n/288)
			cells.append(xy);mean+=Vector2(xy)
			for delta in [Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN]:
				var nb:Vector2i=xy+delta
				var j:=nb.y*288+nb.x
				if nb.x>=0 and nb.x<288 and nb.y>=0 and nb.y<192 and remaining.erase(j):
					open.append(j)
		mean/=cells.size()
		var middle:=cells[0]
		for xy in cells:
			if Vector2(xy).distance_squared_to(mean)<Vector2(middle).distance_squared_to(mean):middle=xy
		var title:="Переправа в дельте"
		var central:=absi(middle.y-96)<=3
		var sea:=middle.x>=200 and middle.y<80
		if central:title="Волчий мост"
		elif sea:title="Пепельная переправа"
		elif middle.y<85:title="Северный мост"
		result.append({"cell":middle,"name":title,"central":central,"sea":sea})
	return result

static func position(cell:Vector2i,physical_scale:float)->Vector2:
	return Vector2(cell)*physical_scale+Vector2.ONE*(floorf(physical_scale*0.5)+0.5)
