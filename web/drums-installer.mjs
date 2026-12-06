/* SPDX-License-Identifier: GPL-3.0-only */
import {productOf,logicalImage,sha256hex,Package} from './fm1pkg.mjs';
import {Updater} from './fm1ota.mjs';
import {makeWriteProgress} from './drums-installer-progress.mjs';
const $=id=>document.getElementById(id);
const words={
en:["First installation over MASHINA or any incompatible firmware erases stored kits, projects and settings. Compatible DRUMS updates preserve them. Save a backup with the previous firmware's tools first.","Connect exactly one FM1 by USB. Close other MIDI apps. Do not disconnect or power off during installation.","I have backed up everything I want to keep and authorize clean initialization if incompatible.","Install MASHINA DRUMS","Verifying package…","Ready","Installation complete. Verify boot and sound on FM1.","Resume only with this same firmware package."],
sr:["Прва инсталација преко MASHINA или другог некомпатибилног фирмвера брише комплете, пројекте и подешавања. Компатибилна DRUMS надоградња их чува. Прво направите резервну копију алатима претходног фирмвера.","Повежите само један FM1 преко USB-а. Затворите друге MIDI програме. Не искључујте кабл или напајање током инсталације.","Сачувао/ла сам потребне податке и дозвољавам брисање некомпатибилних података.","Инсталирај MASHINA DRUMS","Провера пакета…","Спремно","Инсталација завршена. Проверите покретање и звук.","Наставите прекинуту инсталацију само истим пакетом."],
es:["La primera instalación sobre MASHINA u otro firmware incompatible borra kits, proyectos y ajustes. Las actualizaciones compatibles de DRUMS los conservan. Guardá una copia con las herramientas del firmware anterior.","Conectá un solo FM1 por USB. Cerrá otras aplicaciones MIDI. No desconectes ni apagues durante la instalación.","Guardé los datos necesarios y autorizo la inicialización si son incompatibles.","Instalar MASHINA DRUMS","Verificando paquete…","Listo","Instalación completa. Comprobá el arranque y el sonido.","Reanudá solo con este mismo paquete."],
ru:["Первая установка поверх MASHINA или другой несовместимой прошивки удаляет наборы, проекты и настройки. Совместимые обновления DRUMS сохраняют данные. Сделайте резервную копию средствами прежней прошивки.","Подключите только один FM1 по USB. Закройте другие MIDI-приложения. Не отключайте кабель и питание при установке.","Я сохранил нужные данные и разрешаю очистку несовместимых данных.","Установить MASHINA DRUMS","Проверка пакета…","Готово","Установка завершена. Проверьте запуск и звук.","Возобновляйте только с этим же пакетом."],
ja:["旧 MASHINA や非互換ファームウェアからの初回インストールではキット、プロジェクト、設定が消去されます。互換 DRUMS 更新では保持されます。旧ファームウェアのツールで先にバックアップしてください。","FM1 を1台だけ USB 接続し、他の MIDI アプリを閉じます。インストール中は切断・電源オフしないでください。","必要なデータをバックアップし、非互換の場合の初期化を許可します。","MASHINA DRUMS をインストール","パッケージ検証中…","準備完了","完了。起動と音を確認してください。","再開は同じパッケージのみ使用してください。"],
hi:["MASHINA या किसी असंगत फ़र्मवेयर पर पहली स्थापना किट, प्रोजेक्ट और सेटिंग मिटाती है। संगत DRUMS अपडेट डेटा रखते हैं। पुराने फ़र्मवेयर के औज़ारों से पहले बैकअप लें।","USB से केवल एक FM1 जोड़ें। दूसरे MIDI ऐप बंद करें। स्थापना के दौरान केबल या बिजली न हटाएँ।","ज़रूरी डेटा का बैकअप लिया है और असंगत होने पर साफ़ आरंभ की अनुमति है।","MASHINA DRUMS इंस्टॉल करें","पैकेज की जाँच…","तैयार","स्थापना पूरी। स्टार्टअप और ध्वनि जाँचें।","केवल इसी पैकेज से रुकी स्थापना फिर शुरू करें।"]};
let verified=null,busy=false,lang=new URLSearchParams(location.search).get('lang')||'en';
if(!words[lang])lang='en';
const labels={"en":["INSTALLER","Before installing MASHINA DRUMS","Four tracks · 16 dual-layer pads per track · seven drum engines · 16 USER + 16 LIBRARY kits · eight projects A–D · two Bluetooth MIDI controllers.","Use the matching DRUMS Web Library for backups. Do not use the MASHINA installer for this firmware.","Version:","Installer report","Copy this report when asking for help.","Copy report","MASHINA DRUMS user manual","Web Library guide","Copied"],"es":["INSTALADOR","Antes de instalar MASHINA DRUMS","Cuatro pistas · 16 pads de dos capas · siete motores · 16 USER + 16 LIBRARY · ocho proyectos A–D · dos controladores Bluetooth MIDI.","Usá la Web Library de DRUMS para las copias. No uses el instalador de MASHINA.","Versión:","Informe del instalador","Copiá el informe si necesitás ayuda.","Copiar informe","Manual de MASHINA DRUMS","Guía de Web Library","Copiado"],"ja":["インストーラー","MASHINA DRUMS のインストール前に","4トラック · 各16パッド×2レイヤー · 7エンジン · 16 USER + 16 LIBRARY · 8プロジェクト A–D · Bluetooth MIDI 2台。","対応する DRUMS Web Library でバックアップしてください。旧 MASHINA インストーラーは使用しないでください。","バージョン:","インストールレポート","サポートにはこのレポートをコピーしてください。","レポートをコピー","MASHINA DRUMS マニュアル","Web Library ガイド","コピー済み"],"ru":["УСТАНОВЩИК","Перед установкой MASHINA DRUMS","4 дорожки · 16 двухслойных пэдов · 7 движков · 16 USER + 16 LIBRARY · 8 проектов A–D · два Bluetooth MIDI-контроллера.","Используйте Web Library для DRUMS. Не используйте установщик MASHINA.","Версия:","Отчёт установщика","Скопируйте отчёт при обращении за помощью.","Копировать отчёт","Руководство MASHINA DRUMS","Руководство Web Library","Скопировано"],"sr":["ИНСТАЛАТЕР","Пре инсталирања MASHINA DRUMS","Четири траке · 16 двослојних падова по траци · седам енџина · 16 USER + 16 LIBRARY · осам пројеката A–D · два Bluetooth MIDI контролера.","За копије користите одговарајући DRUMS Web Library. Не користите MASHINA инсталатер.","Верзија:","Извештај инсталатера","Копирајте извештај ако вам је потребна помоћ.","Копирај извештај","MASHINA DRUMS упутство","Web Library упутство","Копирано"],"hi":["इंस्टॉलर","MASHINA DRUMS इंस्टॉल करने से पहले","चार ट्रैक · प्रति ट्रैक 16 दो-लेयर पैड · सात इंजन · 16 USER + 16 LIBRARY · आठ प्रोजेक्ट A–D · दो Bluetooth MIDI कंट्रोलर।","बैकअप के लिए संबंधित DRUMS Web Library उपयोग करें। MASHINA इंस्टॉलर उपयोग न करें।","संस्करण:","इंस्टॉलर रिपोर्ट","सहायता के लिए रिपोर्ट कॉपी करें।","रिपोर्ट कॉपी करें","MASHINA DRUMS मार्गदर्शिका","Web Library मार्गदर्शिका","कॉपी किया गया"]};
let manifest=null;
const w=()=>words[lang];
const sampleWarning={"en":"Firmware updates may erase samples. Read FM1 and save your sample collection separately with your current Web Library before updating. Earlier dual-bank samples must be exported and reloaded.","es":"Las actualizaciones pueden borrar las muestras. Antes de actualizar, leé el FM1 y guardá la colección de muestras por separado.","ja":"ファームウェアの更新でサンプルが消える場合があります。更新前にFM1から読み出し、サンプルコレクションを別途保存してください。","ru":"Обновление прошивки может удалить сэмплы. Перед обновлением считайте сэмплы с FM1 и сохраните коллекцию отдельно.","sr":"Ажурирање фирмвера може обрисати семплове. Пре ажурирања прочитајте семплове са FM1 и засебно сачувајте колекцију.","hi":"फ़र्मवेयर अपडेट से सैंपल मिट सकते हैं। अपडेट से पहले FM1 से सैंपल पढ़कर उनका संग्रह अलग से सहेजें।"};
function label(){const t=w();document.documentElement.lang=lang==='sr'?'sr-Cyrl':lang;for(const [i,k] of ['warning','instructions','ackText','install'].entries())$(k).textContent=t[i];for(const [i,k] of ['tool-title','before-title','features','backup-note','version-label','report-title','report-note','copy-report','manual-link','guide-link'].entries())$(k).textContent=labels[lang][i];$('warning').textContent=t[0]+' '+sampleWarning[lang];$('resume-note').textContent=t[7];$('manual-link').href='manual/?lang='+lang;$('guide-link').href='web-library/guide.html?lang='+lang;for(const b of $('lang').querySelectorAll('button')){b.setAttribute('aria-pressed',String(b.dataset.lang===lang));b.disabled=busy;}$('install').disabled=!verified||busy||!$('ack').checked;}
function log(s){$('log').textContent+=s+'\n';}
function status(s){$('status').textContent=s;}
for(const b of $('lang').querySelectorAll('button'))b.onclick=()=>{if(busy)return;lang=b.dataset.lang;const url=new URL(location.href);url.searchParams.set('lang',lang);history.replaceState(null,'',url);label();status(verified?w()[5]:w()[4]);};
$('copy-report').onclick=async()=>{const report='MASHINA DRUMS installer report\nDate: '+new Date().toISOString()+'\nPage: '+location.href+'\nBrowser: '+navigator.userAgent+'\nBuild: '+(manifest?.commit||'unknown')+'\nStatus: '+$('status').textContent+'\nLog:\n'+$('log').textContent;try{await navigator.clipboard.writeText(report);$('copy-state').textContent=labels[lang][10];}catch{$('report-box').hidden=false;$('report-box').value=report;$('report-box').select();}};
$('ack').onchange=label;
label();status(w()[4]);
try{
 const meta=await (await fetch('./firmware/manifest.json',{cache:'no-store'})).json();
 manifest=meta;$('release-stamp').textContent='v1.1 · MASHINA DRUMS · BUILD '+String(meta.commit).slice(0,7);
 if(meta.product!=='FM-1_918'||meta.file!=='mashina-drums-1.1-device-test.fwsc')throw Error('Unexpected manifest');
 const resp=await fetch('./firmware/'+meta.file,{cache:'no-store'});if(!resp.ok)throw Error('Package download failed');
 const raw=new Uint8Array(await resp.arrayBuffer());
 if(await sha256hex(raw)!==meta.sha256||productOf(raw)!==meta.product)throw Error('Package integrity or identity check failed');
 const pkg=new Package(raw);
 if(pkg.product!==meta.product||pkg.flashSize!==0x93000||pkg.appBase!==0x4000||pkg.appOff!==0x4120||pkg.app.size!==0x7CA90||!pkg.entries.some(e=>e.name==='ota.bin'))throw Error('Unexpected firmware package layout');
 verified={image:logicalImage(raw),product:meta.product,flashOffset:pkg.flashEntry.dataOff,flashSize:pkg.flashSize,appBase:pkg.appBase};
 log('Verified '+meta.file+'\nSHA-256: '+meta.sha256+'\nSource: '+meta.commit);
 status(w()[5]);label();
}catch(e){status(String(e));}
$('install').onclick=async()=>{
 if(!verified||busy||!$('ack').checked)return;
 if(!confirm(w()[0]+'\n\n'+sampleWarning[lang]+'\n\n'+w()[7]))return;
 busy=true;label();$('ack').disabled=true;$('bar').removeAttribute('value');
 try{
  const access=await navigator.requestMIDIAccess({sysex:true});
  const up=new Updater(access,log,{refresh:()=>navigator.requestMIDIAccess({sysex:true})});
  const writeProgress=makeWriteProgress(verified.flashOffset,verified.flashSize,verified.appBase);
  const step=(key,n='',addr,len)=>{
   if(key==='write'){
    const percent=writeProgress(addr,len);
    $('bar').value=percent;status('write '+n+' ('+percent+'%)');
   }else{
    if(key==='reboot')$('bar').value=99;
    status(key+' '+n);
    if(key!=='verify')log(key+' '+n);
   }
  };
  const ota=await up.find(id=>id.model==='ota-FM-1');
  if(ota){ota.link.close();if(!(await up.resume(verified.image,step,verified.product)))throw Error('Resume stopped');}
  else await up.install(verified.image,verified.product,step);
  $('bar').value=100;status(w()[6]);log('Verified device identity: '+verified.product);
 }catch(e){status(String(e));log(String(e)+'\n'+w()[7]);}
 finally{busy=false;$('ack').disabled=false;if(!$('bar').hasAttribute('value'))$('bar').value=0;label();}
};
