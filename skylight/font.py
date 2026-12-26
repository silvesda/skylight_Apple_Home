"""Rasterize the entirely local DejaVu Sans typeface labels for a low-RAM TFT."""
from PIL import ImageFont
from pathlib import Path
labels={
'Title':('Skylight',17,1),'Up':('+',26,1),'Dn':('−',25,1),'Offline':('Offline',14,1),
'Toggle':('Ein / Aus',14,1),'On':('Licht an',15,1),'Off':('Licht aus',15,1),
'Info':('EINRICHTUNG',12,1),'Ready':('USB bereit',18,1),'Usb':('Am PC mit der',14,0),
'Help':('Seite verbinden',14,0),'Touch':('Touch testen',15,1),'Good':('Touch OK',16,1),
'Home':('Apple Home',12,1),'NoWifi':('USB',12,1),'Wifi':('WLAN',12,1),
'Pairing':('Kopplung',17,1),'Blink':('Blinken am PC',14,0),'Blink2':('bestätigen',14,0),
'Wait':('Suche Licht',17,1),'Wait2':('Bitte warten',14,0),'Wait3':('USB verbunden',14,0),
'Ready2':('PC öffnen',17,1),'Err':('Bitte Status',14,0),'Err2':('am PC prüfen',14,0),
'Starting':('Start …',18,1),'NoConn':('Keine Antwort',12,1),'Link':('Verbunden',12,1),
'Brightness':('Dimmen',13,1),'Waiting':('Verbinde',12,1),'Code':('Home-Code',13,1),
'Scene1':('Refresh',14,1),'Scene2':('Energize',13,1),'Scene3':('Focus',15,1),
'Scene4':('Relax',15,1),'Scene5':('Rest',15,1),'Scene6':('Fortsetzen',11,1)}
labels.update({
 'PlanTitle':('Tagesplan',14,1),'PlanOpen':('Tagesplan  ›',13,1),'Back':('‹ Home',13,1),
 'StartTitle':('Start · Aufdimmen',12,1),'TimeMissing':('Uhr fehlt',11,1),
 'TimeWait':('Zeit fehlt',11,1),'MinFirst':('Stunden',12,1),'MinSecond':('Minuten',12,1),
 'Bright':('Hellphase',12,1),'Finish':('Aus',12,1),'Daily':('Täglich',13,1),
 'PlanOn':('An',12,1),'PlanOff':('Aus',12,1),'Save':('Speichern',13,1),
 'Details':('Verlauf',12,1),'BackPlan':('‹ Plan',13,1),'Rise':('Aufstehen',13,1),
 'Sleep':('Zu Bett gehen',13,1),'ErrSave':('Speicherfehler',11,1),
 'Dotline':('–',12,1),'Warm':('Rest ↑',12,1),'LightsOut':('Licht aus',12,1),
 'List1':('Refresh',12,1),'List2':('Energize',12,1),'List3':('Focus',12,1),
 'List4':('Relax',12,1),'List5':('Rest ↓',12,1),'Now':('Jetzt',12,1),
 'Preview':('Verlauf',12,1),'SaveOk':('Gespeichert',12,1),
 'StartDay':('Startzeit',12,1),'Hh':('Std.',11,1),'Mm':('Min.',11,1),
 'Opening':('Plan',13,1),'Closing':('Zurück',12,1),'Go':('Start',12,1),
 'DawnTimes':('Hell',12,1),'Arrow':('›',18,1),'SmallOff':('Aus',11,0)})
labels.update({
 'Centre':('Ändern  ›',13,1),'Allocation':('Dauer',14,1),
 'MiddleInfo':('Energize je',12,1),'AndFocus':('Focus gesamt',12,1),
 'Hour1':('1 h',19,1),'Hour2':('2 h',19,1),'Hour3':('3 h',19,1),
 'Hour4':('4 h',19,1),'Hour6':('6 h',19,1),'Apply':('Übernehmen',14,1),
 'Rise':('Jetzt aufstehen',13,1),'Sleep':('Jetzt zu Bett gehen',13,1)})
labels.update({
 'Brand':('Skylight',14,1),'App':('App',13,1),'AppTitle':('Web-App',13,1),
 'Manual':('Manuell',13,1),'LocalURL':('skylight.local:8080',13,1),'Outside':('Kein aktiver Plan',13,1),'WebCode':('Code',13,1),'WebOff':('Zugriff ausschalten',12,1),
 'Connected':('Verbunden',14,1),'CloseApp':('Schliessen',12,1),
 'NoAccess':('Web-App aus?',15,1),'Device1':('Alle Handys',14,0),
 'Device2':('werden getrennt.',14,0),'Device3':('Apple Home und',14,0),
 'Device4':('Tagesplan bleiben.',14,0),'TurnOff':('Ausschalten',13,1),
 'NoCode':('App neu öffnen',13,1),'Abort':('Abbrechen',13,1),
 'WaitWiFi':('Warte auf WLAN',14,1),'WebFail':('App nicht bereit',13,1),
 'PairAgain':('Erneut öffnen',12,1),'WebSetup':('WLAN prüfen',12,0)})
for size,px in [('B',27),('S',13)]:
 for j,c in enumerate('0123456789:-'):
  labels[size+str(j)]=(c,px,1)
with open('Skylight/labels.h','w') as f:
 print('#pragma once\n// DejaVu Sans. See licenses/DejaVu.txt\nnamespace panel { struct Label{uint8_t w,h;const uint8_t* gray;};',file=f)
 for k,(t,h,bold) in labels.items():
  font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',h)
  im=font.getmask(t,mode='L');a=list(im)+[0]
  w,y=im.size
  if k.startswith('Scene'):print(k,w)
  assert w<=149
  data=','.join(map(str,[(a[i]&240)|(a[i+1]>>4) for i in range(0,len(a)-1,2)]))
  print(f'const uint8_t g{k}[] PROGMEM={{{data}}};\nconst Label {k}={{{w},{y},g{k}}};',file=f)
 for size in ['B','S']:
  print('const Label* const digits'+size+'[] = {'+','.join('&'+size+str(j) for j in range(12))+'};',file=f)
 print('}',file=f)
