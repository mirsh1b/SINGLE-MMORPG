extends RefCounted
# Two rotating, verified generations. Replacement only ever touches this game's named files.
var directory:=""
var sequence:=0
var last_bank:=-1
var allow_import:=false
var blocked:=false
var last_error:=""
var enabled:=true
func configure(override_path:String="")->void:
	directory=ProjectSettings.globalize_path("user://")
	if not override_path.is_empty():directory=override_path;return
	var args:=OS.get_cmdline_user_args()
	for i in args.size()-1:
		if args[i]=="--save-root":
			var custom:=args[i+1].strip_edges().simplify_path()
			if custom.is_absolute_path():directory=custom;allow_import=true
			else:blocked=true;last_error="Каталог сохранения должен быть абсолютным."
			return
	var launch_args:=OS.get_cmdline_args()
	if "--script" in launch_args or "-s" in launch_args:enabled=false
func _file(dir:String,bank:int)->String:return dir.path_join("single-world-%d.json"%bank)
func _read(path:String)->Dictionary:
	if not FileAccess.file_exists(path):return {}
	var file:=FileAccess.open(path,FileAccess.READ)
	if file==null or file.get_length()>72000000:return {}
	var value:Variant=JSON.parse_string(file.get_as_text())
	if not value is Dictionary:return {}
	if not value.has("generation") or not value.get("data") is Dictionary:return {}
	if not value.generation is float and not value.generation is int:return {}
	if value.generation!=floor(value.generation) or value.generation<1 or value.generation>2147483647:return {}
	return value
func restore(bridge:WorldBridge)->bool:
	if blocked:return false
	if not enabled:return true
	var source:=directory
	var exists:=FileAccess.file_exists(_file(source,0)) or FileAccess.file_exists(_file(source,1))
	# Existing user:// data can be imported into an empty portable game directory; leave the originals untouched.
	if not exists and allow_import and directory!=ProjectSettings.globalize_path("user://"):
		source=ProjectSettings.globalize_path("user://")
		exists=FileAccess.file_exists(_file(source,0)) or FileAccess.file_exists(_file(source,1))
	if not exists:return true
	var a:=_read(_file(source,0));var b:=_read(_file(source,1))
	var entries:Array=[a,b] if int(a.get("generation",0))>=int(b.get("generation",0)) else [b,a]
	for entry:Dictionary in entries:
		if not entry.is_empty() and bridge.restore_snapshot(entry.data):
			sequence=maxi(int(a.get("generation",0)),int(b.get("generation",0))) if source==directory else 0
			last_bank=(0 if entry==a else 1) if source==directory else -1
			return true
	blocked=true;last_error="Сохранение не распознано. Файлы оставлены без изменений.";return false
func persist(bridge:WorldBridge)->bool:
	if blocked:return false
	if not enabled:return true
	if DirAccess.make_dir_recursive_absolute(directory)!=OK:
		last_error="Не удалось создать каталог сохранений.";return false
	var prior:=maxi(int(_read(_file(directory,0)).get("generation",0)),int(_read(_file(directory,1)).get("generation",0)))
	if prior>sequence:
		last_error="Мир изменён другой копией игры. Файлы не перезаписаны.";blocked=true;return false
	var next:=sequence+1
	var data:=bridge.snapshot()
	if data.is_empty():last_error="Не удалось подготовить состояние мира.";return false
	var bank:=1-last_bank if last_bank>=0 else next%2
	var target:=_file(directory,bank)
	var temp:=target+".tmp."+str(OS.get_process_id())
	var file:=FileAccess.open(temp,FileAccess.WRITE)
	if file==null:last_error="Не удалось открыть сохранение для записи.";return false
	file.store_string(JSON.stringify({"generation":next,"data":data}));file.flush();file.close()
	if int(_read(temp).get("generation",0))!=next:last_error="Проверка записанного файла не прошла.";return false
	# On Windows renaming over an existing file is not guaranteed. The other bank remains intact.
	if FileAccess.file_exists(target) and DirAccess.remove_absolute(target)!=OK:last_error="Файл сохранения занят.";return false
	if DirAccess.rename_absolute(temp,target)!=OK:last_error="Не удалось завершить сохранение.";return false
	sequence=next;last_bank=bank;last_error="";return true
