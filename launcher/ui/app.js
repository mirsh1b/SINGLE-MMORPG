'use strict';
const q = id => document.getElementById(id);
let state = null, toastTimer;
function text(id, value) { q(id).textContent = String(value); }
function toast(value) { text('toast', value); q('toast').hidden = false; clearTimeout(toastTimer); toastTimer = setTimeout(() => q('toast').hidden = true, 5000); }
const stages={check:'Проверяем релизы',download:'Загрузка пакета',extract:'Распаковка и проверка',verify:'Контроль игровых файлов'};
function render(s) {
 state=s; text('status',s.status);text('detail',s.detail);
 const connected=s.connected, known=!!s.checked;
 text('release-game',s.gameLatest?'v'+s.gameLatest:known&&connected?'Нет версии для установки':'Нет данных');
 q('netdot').className='dot '+(known?(connected?'ok':'bad'):'');
 text('nettext',known?(connected?'GitHub доступен':'Офлайн · локальный запуск'):'Проверяем соединение');
 q('status-icon').className='status-icon '+(s.canPlay?'':connected?'warn':known?'bad':'warn');
 const checkedText=known?new Date(s.checked).toLocaleTimeString('ru-RU',{hour:'2-digit',minute:'2-digit'}):'Проверяем';
 q('checked').querySelector('span').textContent=checkedText;
 text('game-version',s.gameVersion?'v'+s.gameVersion:'не установлена');text('launcher-version','v'+s.launcherVersion);
 text('progress-label',stages[s.stage]||(s.canPlay?'Игровые файлы готовы':'Готовность установки'));
 const progress=s.busy?s.progress:s.canPlay?100:0;
 text('percent',progress+'%');q('fill').value=progress;
 const installing=s.canInstall&&!s.canPlay&&!s.busy;
 text('play-text',installing?(s.gameVersion?'ОБНОВИТЬ ИГРУ':'УСТАНОВИТЬ ИГРУ'):'ИГРАТЬ');
 q('play').disabled=s.busy||(!s.canPlay&&!s.canInstall);q('play').title=s.canInstall?'Скачать и проверить игровой пакет':s.canPlay?'Запустить локальную игру':'Игра ещё не установлена';
 q('check').disabled=s.busy;q('install').hidden=!(s.canInstall&&s.canPlay);q('install').disabled=s.busy;q('cancel').hidden=!s.canCancel;q('self-row').hidden=!s.canSelfUpdate;q('self').disabled=s.busy;
 q('verify').disabled=!s.canVerify;text('platform',s.platform);text('directory',s.directory);text('trust',s.signed?'GitHub · Ed25519 · SHA-256':'Официальный GitHub · SHA-256');
}
async function refresh(){try{const r=await fetch('api/state',{cache:'no-store'});if(!r.ok)throw Error('Лаунчер недоступен');render(await r.json());}catch(e){if(!state)toast('Не удалось подключиться к локальному лаунчеру.');}}
async function action(name){try{const r=await fetch('api/'+name,{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});const d=await r.json();if(!r.ok)throw Error(d.error||'Операция недоступна');await refresh();}catch(e){toast(e.message);}}
q('play').onclick=()=>action(state?.canPlay?'play':'install');q('install').onclick=()=>action('install');q('check').onclick=()=>action('check');q('cancel').onclick=()=>action('cancel');q('self').onclick=()=>action('self');q('verify').onclick=()=>action('verify');q('folder').onclick=()=>action('folder');q('exit').onclick=()=>action('quit');q('settings').onclick=()=>q('prefs').showModal();q('close-settings').onclick=()=>q('prefs').close();
refresh();setInterval(refresh,700);
