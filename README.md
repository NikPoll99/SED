# Sistema di allarme silenzioso — SED

Prototipo didattico basato su ESP32: usa un sensore a ultrasuoni HC-SR04 per
rilevare una presenza, pulsanti per gli stati e l'inserimento del codice,
segnalazioni tramite LED e buzzer e un messaggio Bluetooth al dispositivo
associato. Il firmware modella il comportamento come una macchina a stati.

## Contenuto

- `prog_SED_finale.ino` — firmware per ESP32.
- `PIN.xlsx` — mappa dei GPIO e dei componenti collegati.
- `sed_config.example.h` — esempio di configurazione locale, senza un codice
  di accesso attivo.
- [Relazione del progetto (PDF)](docs/Progetto%20SED.pdf).

Il DOCX e lo schema con i nomi degli autori non sono inclusi.

## Requisiti

- Arduino IDE o Arduino CLI con il core ESP32 installato.
- Librerie Arduino `Ultrasonic` ed `EasyBuzzer`.
- `BluetoothSerial` è fornita dal core ESP32.

## Configurazione e caricamento

Prima di compilare, creare una configurazione locale nella stessa cartella dello
sketch:

```powershell
Copy-Item sed_config.example.h sed_config.h
```

Modificare `my_password` in `sed_config.h` con la sequenza locale desiderata.
Il codice usa i valori `1`, `2` e `3` per distinguere la durata della pressione;
`-1` completa le posizioni non usate. Il valore segnaposto iniziale disabilita
l'accesso finché non viene configurato. `sed_config.h` è escluso da Git: non
pubblicare né committare il codice di accesso scelto.

Aprire `prog_SED_finale.ino` nell'IDE, selezionare la scheda ESP32 e la porta
seriale, quindi compilare e caricare lo sketch. Il dispositivo Bluetooth si
annuncia come `ESP32SED`.
