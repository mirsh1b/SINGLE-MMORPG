'use strict';
const q = id => document.getElementById(id);
let state = null, toastTimer, refreshing = false, failures = 0, quitting = false, renderedLog = '';
let pageId = newPageId();
const stages = {check:'Запрос официального релиза',download:'Скачивание пакета',extract:'Распаковка и проверка',verify:'Контроль игровых файлов',startup:'Запуск',shutdown:'Завершение'};
const dateFormatter = new Intl.DateTimeFormat('ru-RU',{year:'numeric',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit',second:'2-digit',timeZone:'UTC'});
const timeFormatter = new Intl.DateTimeFormat('ru-RU',{hour:'2-digit',minute:'2-digit',second:'2-digit',timeZone:'UTC'});
function newPageId() { return Array.from(crypto.getRandomValues(new Uint8Array(16)),x=>x.toString(16).padStart(2,'0')).join(''); }
function setText(id,value) { const el=q(id),v=String(value);if(el.textContent!==v)el.textContent=v; }
function toast(value) { setText('toast',value);q('toast').hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>q('toast').hidden=true,5000); }
function dateText(value) { if(!value)return 'Неизвестно';const d=new Date(value);return Number.isNaN(d.getTime())?'Неизвестно':dateFormatter.format(d)+' UTC'; }
function version(value,fallback='—') { return value?'v'+value:fallback; }
function badge(id,label,type='') { setText(id,label);q(id).className='badge '+type; }
function renderLog(events) {
 const list=Array.isArray(events)?events:[],key=JSON.stringify(list);
 if(key===renderedLog)return;renderedLog=key;
 const box=q('events'),end=box.scrollTop+box.clientHeight>=box.scrollHeight-15;
 const oldTop=box.scrollTop,fragment=document.createDocumentFragment();
 for(const row of list){
  const line=document.createElement('div');line.className='event '+(['ok','warn','error'].includes(row.level)?row.level:'');
  const t=document.createElement('time');t.dateTime=row.at||'';const date=new Date(row.at);t.textContent=Number.isNaN(date.getTime())?'—':timeFormatter.format(date)+' UTC';
  const copy=document.createElement('div'),b=document.createElement('b');b.textContent=row.message||stages[row.stage]||'Операция';copy.append(b);
  if(row.detail){const detail=document.createElement('small');detail.textContent=row.detail;copy.append(detail);}
  line.append(t,copy);fragment.append(line);
 }
 if(!list.length){const empty=document.createElement('p');empty.className='empty';empty.textContent='Пока нет событий.';fragment.append(empty);}
 box.replaceChildren(fragment);if(end)box.scrollTop=box.scrollHeight;else box.scrollTop=oldTop;
 setText('log-count',list.length?'Событий: '+list.length+' · сеанс':'Реальные события сеанса');
}
function render(s) {
 if(quitting)return;state=s;
 setText('status',s.status);setText('detail',s.detail);
 const connected=s.connected,known=!!s.checked;
 q('netdot').className='dot '+(known?(connected?'ok':'bad'):'');
 setText('nettext',known?(connected?'GitHub доступен':'Офлайн · локальный запуск'):'Проверяем соединение');
 q('status-icon').className='status-icon '+(s.canPlay?'':connected?'warn':known?'bad':'warn');
 setText('checked',known?dateText(s.checked):'Ожидаем');
 setText('game-version',version(s.gameVersion,'не установлена'));setText('game-latest',version(s.gameLatest));
 setText('launcher-version',version(s.launcherVersion));setText('launcher-latest',version(s.launcherLatest));
 setText('game-date',dateText(s.gamePublishedAt));setText('game-latest-date',dateText(s.gameLatestPublishedAt));
 setText('launcher-date',dateText(s.launcherPublishedAt));setText('launcher-latest-date',dateText(s.launcherLatestPublishedAt));
 setText('release-tag',s.releaseTag||'—');setText('platform',s.platform||'—');setText('directory',s.directory||'—');
 setText('trust',s.signed?'GitHub · Ed25519 · SHA-256':'Официальный GitHub · SHA-256');
 badge('game-badge',s.canInstall?'Доступно обновление':s.canPlay?'Готово':s.gameVersion?'Проверить':'Не установлена',s.canInstall?'notice':s.canPlay?'ready':'');
 badge('launcher-badge',s.canSelfUpdate?'Доступно обновление':s.launcherLatest?(s.launcherLatest===s.launcherVersion?'Актуальна':'Нет обновления'):'Нет данных',s.canSelfUpdate?'notice':s.launcherLatest?'ready':'');
 setText('progress-label',stages[s.stage]||(s.canPlay?'Игровые файлы готовы':'Готовность установки'));
 const measured=s.busy?s.progressKnown:s.canPlay;
 const progress=s.busy?Math.max(0,Math.min(100,s.progress)):100;
 setText('percent',measured?progress+'%':'—');if(measured)q('fill').value=progress;else q('fill').removeAttribute('value');
 const busy=s.busy||s.closing;
 const installing=s.canInstall&&!s.canPlay&&!busy;
 setText('play-text',installing?(s.gameVersion?'ОБНОВИТЬ ИГРУ':'УСТАНОВИТЬ ИГРУ'):'ИГРАТЬ');
 q('play').disabled=busy||(!s.canPlay&&!s.canInstall);q('play').title=s.canPlay?'Запустить локальную игру':s.canInstall?'Скачать и проверить игровой пакет':'Игра ещё не установлена';
 q('check').disabled=busy;q('install').hidden=!(s.canInstall&&s.canPlay);q('install').disabled=busy;q('cancel').hidden=!s.canCancel;q('cancel').disabled=!s.canCancel;q('self-row').hidden=!s.canSelfUpdate;q('self').disabled=busy;q('verify').disabled=!s.canVerify||busy;
 renderLog(s.events);
}
async function request(path,options={}){
 const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),5000);
 try{return await fetch(path,{...options,signal:ctrl.signal,cache:'no-store'});}finally{clearTimeout(timer);}
}
function post(name,data={}){return request('api/'+name,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});}
async function refresh(){
 if(refreshing||quitting)return;refreshing=true;
 try{const r=await request('api/state');if(!r.ok)throw Error('Лаунчер недоступен');const s=await r.json();failures=0;render(s);}catch(e){if(++failures>=2&&!quitting){setText('status','Нет связи с локальным лаунчером');setText('detail','Если окно закрыто, процесс не будет продолжать работу в фоне.');for(const id of ['play','install','check','self','verify','cancel'])q(id).disabled=true;}}
 finally{refreshing=false;}
}
async function action(name){
 if(quitting)return;
 try{const r=await post(name);const d=await r.json();if(!r.ok)throw Error(d.error||'Операция недоступна');await refresh();}catch(e){toast(e.message||'Локальный лаунчер недоступен.');}
}
let heartbeatBusy=false;
async function heartbeat(){if(quitting||heartbeatBusy)return;heartbeatBusy=true;try{await post('window/ping',{id:pageId});}catch(_){}finally{heartbeatBusy=false;}}
function closingDocument(){
 const payload=JSON.stringify({id:pageId});
 // This event fires for page close/navigation, not for mere minimize or
 // switching tabs. A new document obtains a new ID within the reload grace.
 if(!navigator.sendBeacon('api/window/close',new Blob([payload],{type:'application/json'})))fetch('api/window/close',{method:'POST',headers:{'Content-Type':'application/json'},body:payload,keepalive:true}).catch(()=>{});
}
window.addEventListener('pagehide',closingDocument);
window.addEventListener('pageshow',event=>{if(event.persisted){pageId=newPageId();heartbeat();refresh();}});
async function quit(){
 if(quitting)return;quitting=true;setText('status','Закрываем лаунчер');setText('detail','Отменяем незавершённые операции. Игра продолжит работать.');
 for(const button of document.querySelectorAll('button'))button.disabled=true;
 q('prefs').close();
 try{const r=await post('quit');if(!r.ok)throw Error('Ошибка завершения');setText('detail','Запрошено завершение. Если используется обычный браузер, эту вкладку можно закрыть.');}catch(e){setText('detail','Нет связи с лаунчером. Эту вкладку можно закрыть.');}
}
q('play').onclick=()=>action(state?.canPlay?'play':'install');q('install').onclick=()=>action('install');q('check').onclick=()=>action('check');q('cancel').onclick=()=>action('cancel');q('self').onclick=()=>action('self');q('verify').onclick=()=>action('verify');q('folder').onclick=q('folder-foot').onclick=()=>action('folder');q('exit').onclick=q('exit-dialog').onclick=quit;q('settings').onclick=()=>q('prefs').showModal();q('close-settings').onclick=()=>q('prefs').close();
heartbeat();refresh();setInterval(heartbeat,4000);setInterval(refresh,700);
