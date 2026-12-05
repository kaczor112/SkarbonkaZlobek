/*
  SkarbonkaZlobek — instrukcja wymiany sterownika
  Płytka do tego projektu to klasyczne Arduino Uno R3 z układem ATmega328P (5 V).

  Co robi skarbonka
  Moneta lub banknot przelatuje między nadajnikiem podczerwieni a odbiornikiem.
  Zasłonięcie albo odsłonięcie dowolnej wiązki włącza przekaźnik na 30 sekund.
  Kolejna zmiana zaczyna odliczanie od początku, także podczas pracy przekaźnika.
  Czas do wyłączenia liczymy od ostatniej zmiany, np. od odsłonięcia wiązki.

  Co pokazuje wbudowana dioda „L” (LED_BUILTIN, pin D13)
  Przekaźnik wyłączony, A5 = HIGH    → 1 s świeci, 1 s jest zgaszona (pełny cykl 2 s).
  Przekaźnik włączony,  A5 = LOW     → 125 ms świeci, 125 ms jest zgaszona (pełny cykl 500 ms).
  Po zmianie trybu dioda zaczyna od świecenia. Kolejna wpłata w szybkim trybie
  przedłuża pracę przekaźnika, a dioda utrzymuje swój rytm.

  Podłączenie po stronie 5 V
  Przewody podłącz przy wyłączonym zasilaniu. Próby wykonuj z odłączonym obwodem
  230 V. Podłączenie strony sieciowej przekaźnika powierz elektrykowi.
  1. Do prób zasil Uno przez USB. Czujniki i moduł przekaźnika można zasilić
     z osobnego, stabilizowanego zasilacza 5 V o wydajności dobranej do ich
     łącznego poboru prądu. Połącz GND tego zasilacza z GND Arduino. W tym
     układzie jego +5 V doprowadź wyłącznie do czujników i modułu przekaźnika.
  2. Każdy nadajnik IR ma dwa przewody. Czerwony podłącz do +5 V, czarny do GND.
     Ustaw nadajnik naprzeciw jego odbiornika, po drugiej stronie szczeliny.
  3. Każdy odbiornik IR ma dodatkowy przewód OUT. Czerwony podłącz do +5 V,
     czarny do wspólnego GND, a OUT (biały lub żółty) do osobnego wejścia Uno.
     Pierwszy OUT podłącz do D3, drugi do D4 i tak dalej, aż do dziesiątego na D12.
     Odbiorniki mają wyjście typu „otwarty kolektor”. Mogą ściągnąć wejście do
     GND. W pozostałym czasie wbudowany rezystor w Uno utrzymuje stan HIGH.
  4. Użyj modułu przekaźnikowego z wejściem IN zgodnym z 5 V, aktywnym stanem
     LOW. Podłącz A5 do IN, GND modułu do wspólnego GND, a VCC modułu 5 V do +5 V.
     A5 podaje sygnał sterujący. Sama cewka przekaźnika wymaga osobnego sterownika.
  5. Dioda „L” jest już na Uno. D13 pozostaw bez przewodu. Piny D0 i D1 służą
     do komunikacji szeregowej podczas wgrywania i testów.

  Jak wgrać program na płytkę zastępczą
  1. Umieść plik SkarbonkaZlobek.ino w folderze SkarbonkaZlobek. Otwórz go
     w Arduino IDE. Jeśli IDE zaproponuje utworzenie takiego folderu, zatwierdź.
  2. Podłącz Uno kablem USB do przesyłania danych. W menedżerze płytek IDE
     zainstaluj pakiet „Arduino AVR Boards”. Zawiera wszystkie potrzebne biblioteki.
  3. W menu Narzędzia wybierz płytkę „Arduino Uno” z tego pakietu i port
     podłączonego Uno (np. COM3 w Windows). Wybierz „Weryfikuj”, potem „Wgraj”.
  4. Do testów pozostaw włączone TEST_SERIAL i ustaw monitor portu na 115200.
     Po restarcie zobaczysz „Start programu!”, a po zmianie wiązki „Uruchomiono!”.
     Przed wgraniem wersji docelowej dodaj // na początku linii #define TEST_SERIAL
     i ponownie wybierz „Wgraj”. Dioda i przekaźnik działają w obu wersjach.

  Sprawdzenie po wymianie
  • Przy pustej szczelinie obserwuj diodę „L”. Powinna migać w wolnym rytmie.
  • Zasłoń i odsłoń kolejno każdą wiązkę. A5 ma przejść do LOW, a „L” migać
    szybko. Jedna moneta może dać kilka komunikatów, gdy przetnie kilka wiązek.
  • Przerwij wiązkę ponownie po 29 s. Przekaźnik ma pozostać włączony przez
    kolejne 30 s od ostatniej zmiany, a potem puścić. „L” wróci do wolnego rytmu.
  • Przy wszystkich nadajnikach włączonych wrzuć 1 grosz środkiem i przy obu
    końcach szczeliny. Jeśli któraś próba nie uruchamia A5, sprawdź tę parę
    osobno, jej przewód OUT i wspólną masę. Sprawdź też, czy po zasłonięciu
    wiązki odbiornik wciąż widzi światło z sąsiedniego nadajnika.

  Jak czytać kod
  GND to masa, czyli poziom odniesienia 0 V. Na tym Uno LOW oznacza napięcie
  bliskie 0 V, a HIGH napięcie bliskie 5 V. Rejestr portu przechowuje po
  jednym bicie (0 lub 1) dla każdego pinu. Maska wskazuje bity do zmiany.
  constexpr oznacza stałą znaną przy kompilacji. uint8_t i uint32_t to liczby
  całkowite bez znaku o szerokości odpowiednio 8 i 32 bitów.
  Sprzęt zapamiętuje zmianę wejścia we fladze przerwania PCINT. Dzięki temu
  nawet gdy impuls minie przed odczytem pinu w pętli, procedura obsłuży zgłoszenie.

  Dokumentacja do odtworzenia zestawu
  Płytka i rozkład pinów      https://docs.arduino.cc/hardware/uno-rev3/
  Wgrywanie programu         https://support.arduino.cc/hc/en-us/articles/4733418441116
  Czujnik Botland DNG-18691  https://botland.com.pl/czujniki-ruchu/18691-czujnik-przerwania-wiazki-ir-led-5mm-0-100cm-5904422360603.html
*/

#include <Arduino.h>         // Podstawowe funkcje Uno, nazwy pinów i zegar millis().
#if !defined(__AVR_ATmega328P__)  // Sprawdź podczas kompilacji, czy wybrany układ ma właściwe rejestry.
#error "Wybierz klasyczne Arduino Uno (ATmega328P)."  // Zatrzymaj kompilację dla innego procesora.
#endif                       // Koniec sprawdzania typu procesora.
#include <avr/interrupt.h>   // Udostępnia ISR, czyli procedurę wywoływaną przez sprzętowe przerwanie.
#include <util/atomic.h>     // Pozwala na chwilę chronić wspólne dane przed zmianą przez przerwanie.

#define TEST_SERIAL          // Zakomentuj tę jedną linię, aby wyłączyć komunikaty testowe.

constexpr uint32_t relayHoldMs = 30000UL;        // 30 000 milisekund od ostatniej zmiany do wyłączenia A5.
constexpr uint32_t idleLedHalfMs = 1000UL;       // W spoczynku tyle trwa samo świecenie albo samo zgaszenie.
constexpr uint32_t activeLedHalfMs = 125UL;      // Przy włączonym przekaźniku tyle trwa każda z tych dwóch faz.
constexpr uint8_t relayMask = _BV(PC5);         // Jedynka na pozycji PC5 wskazuje w porcie C wyłącznie pin A5.
constexpr uint8_t sensorMaskD = 0b11111000;     // Jedynki włączają czujniki D3–D7 na bitach 3–7 portu D.
constexpr uint8_t sensorMaskB = 0b00011111;     // Bity 0–4 to D8–D12. Bit 5 diody D13 ma zero, więc nie wyzwoli A5.
constexpr uint8_t sensorFlags = _BV(PCIF2) | _BV(PCIF0);  // Znak | łączy flagi obu grup czujników.

volatile uint32_t lastChangeMs = 0;  // Czas ostatniego zdarzenia. volatile wymusza odczyt wartości zmienianej w ISR.
uint32_t ledPhaseStartMs = 0;        // Czas rozpoczęcia bieżącej fazy świecenia lub zgaszenia.
bool ledOn = true;                   // true oznacza diodę zapaloną. Od tego stanu zaczynamy po starcie.
bool ledFast = false;                // Zapamiętany tryb diody. false oznacza wolne miganie.

#ifdef TEST_SERIAL                                   // Ten fragment zostanie dołączony tylko w wersji testowej.
constexpr char eventMessage[] = "Uruchomiono!";      // Tekst wysyłany po wykryciu zmiany.
constexpr int eventLineBytes = sizeof(eventMessage) - 1 + 2;  // Pomijamy końcowe zero tekstu i dodajemy znaki CR i LF.
volatile uint8_t pendingMessages = 0;                // Liczba zgłoszeń czekających na wysłanie (0–255).
#endif                                               // Koniec danych diagnostyki.

ISR(PCINT2_vect) {             // Sprzęt uruchamia tę procedurę po wykryciu zmiany w grupie D3–D7.
    PORTC &= ~relayMask;       // Wyzeruj tylko bit A5. Stan LOW natychmiast włącza moduł przekaźnika.
    lastChangeMs = millis();   // Zapamiętaj czas w milisekundach od startu. Każde zbocze odnawia pełne 30 s.
#ifdef TEST_SERIAL             // Podczas testów zleć wydruk głównej pętli.
    if (pendingMessages < UINT8_MAX) {  // Pełny licznik zatrzymuje się na 255 i nie zawija do zera.
        ++pendingMessages;              // Dodaj jedno zgłoszenie. Sam wydruk odbędzie się później.
    }                                   // Koniec dopisywania zgłoszenia.
#endif                         // Koniec części testowej przerwania.
}                              // Powrót z przerwania do przerwanej pracy programu.

ISR(PCINT0_vect, ISR_ALIASOF(PCINT2_vect));  // Zmiany na D8–D12 kieruj wprost do tej samej procedury.

void setup() {                 // Arduino wykonuje setup() raz po włączeniu zasilania lub resecie.
    digitalWrite(A5, HIGH);    // Zapisz stan spoczynkowy A5 jeszcze przed przełączeniem pinu na wyjście.
    pinMode(A5, OUTPUT);       // Od tej chwili A5 jest wyjściem cyfrowym i podaje HIGH na wejście modułu.
    pinMode(LED_BUILTIN, OUTPUT);     // Wbudowana dioda „L” ma być sterowana przez program.
    digitalWrite(LED_BUILTIN, HIGH);  // Rozpocznij pierwszą fazę od zapalonej diody.
    ledPhaseStartMs = millis();       // Od tej chwili odmierzaj pierwszą fazę świecenia w spoczynku.

    for (uint8_t pin = 3; pin <= 12; ++pin) {  // Przejdź kolejno przez numery pinów od D3 do D12 włącznie.
        pinMode(pin, INPUT_PULLUP);            // Włącz wejście i jego wewnętrzny rezystor podciągający do 5 V.
    }                                          // Po D12 wszystkie wejścia czujników są gotowe.

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {  // Na czas konfiguracji wstrzymaj obsługę przerwań.
        PCMSK2 = sensorMaskD;            // W grupie portu D nasłuchuj tylko na wybranych wejściach.
        PCMSK0 = sensorMaskB;            // W grupie portu B nasłuchuj na D8–D12. Dioda jest poza maską.
        PCIFR = sensorFlags;             // Zapis jedynek kasuje stare zgłoszenia powstałe przy konfiguracji.
        PCICR |= _BV(PCIE2) | _BV(PCIE0);  // Włącz obie grupy. PCINT zgłasza przejścia LOW→HIGH i HIGH→LOW.
    }                                    // Przywróć wcześniejszy stan obsługi przerwań.

#ifdef TEST_SERIAL                       // Uruchom port tylko wtedy, gdy włączono wersję testową.
    Serial.begin(115200);                // Taką samą prędkość ustaw w monitorze portu szeregowego.
    Serial.println(F("Start programu!"));  // Potwierdź start. F() przechowuje tekst w pamięci programu.
#endif                                   // Koniec uruchamiania diagnostyki.
}                                        // Po setup() Arduino zaczyna powtarzać loop().

void updateHeartbeat(uint32_t nowMs, bool relayActive) {  // Aktualizuj diodę według czasu i bieżącego stanu A5.
    if (relayActive != ledFast) {       // Przekaźnik właśnie zmienił stan, więc przełącz rytm diody.
        ledFast = relayActive;          // Zapamiętaj nowy rytm. Kolejna wpłata w tym samym trybie go nie resetuje.
        ledOn = true;                   // Pierwszą fazą nowego rytmu jest świecenie.
    } else {                            // Stan przekaźnika się nie zmienił. Odmierz następną połowę mignięcia.
        const uint32_t halfMs = ledFast ? activeLedHalfMs : idleLedHalfMs;  // Wybierz czas jednej fazy dla bieżącego trybu.
        if (nowMs - ledPhaseStartMs < halfMs) {  // Odejmowanie bez znaku działa również po zawinięciu millis().
            return;                              // Jeszcze za wcześnie. Oddaj sterowanie bez czekania.
        }                                        // Upłynął czas świecenia albo zgaszenia.
        ledOn = !ledOn;                 // Znak ! odwraca wartość, więc zapalona dioda zgaśnie lub odwrotnie.
    }                                   // Znamy stan diody na początek nowej fazy.
    ledPhaseStartMs = nowMs;            // Zapamiętaj początek tej fazy.
    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);  // Ustaw pin diody raz przy rozpoczęciu fazy.
}                                       // Zakończ obsługę diody. Czujniki przez cały czas korzystają z przerwań.

void loop() {                           // Ta pętla powtarza się przez cały czas pracy sterownika.
    uint32_t nowMs = 0;                 // Jednego odczytu zegara użyjemy do przekaźnika i diody.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { // Chroni 32-bitowy czas i decyzję o wyłączeniu na 8-bitowym Uno.
        nowMs = millis();               // Odczytaj zegar, gdy przerwanie nie może podmienić czasu ostatniej wpłaty.
        if ((PORTC & relayMask) == 0 &&            // A5 jest LOW, czyli przekaźnik jest aktualnie włączony.
            nowMs - lastChangeMs >= relayHoldMs && // Od ostatniej zmiany upłynęło przynajmniej 30 sekund.
            (PCIFR & sensorFlags) == 0) {          // Żadna nowa zmiana na czujnikach nie czeka na obsługę.
            PORTC |= relayMask;                    // Ustaw tylko A5 na HIGH. Przekaźnik wraca do spoczynku.
        }                                          // Do wyłączenia muszą być spełnione wszystkie trzy warunki.
    }                                   // Przywróć przerwania przed obsługą diody i portu szeregowego.
    updateHeartbeat(nowMs, (PORTC & relayMask) == 0);  // Odczytaj stan wyjścia A5 i dobierz rytm diody.

#ifdef TEST_SERIAL                      // Wersja docelowa pomija cały poniższy fragment.
    if (pendingMessages != 0 && Serial.availableForWrite() >= eventLineBytes) {  // Czy w buforze zmieści się cały wiersz?
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {  // Zabezpiecz zmniejszanie licznika przed równoczesnym zgłoszeniem.
            --pendingMessages;               // Zdejmij jedno zgłoszenie z kolejki.
        }                                    // Przywróć przerwania przed wysłaniem tekstu.
        Serial.println(eventMessage);        // Wyślij „Uruchomiono!” i koniec linii bez czekania na wolne miejsce.
    }                                        // Reszta zgłoszeń poczeka do kolejnych obiegów pętli.
#endif                                  // Koniec diagnostyki testowej.
}                                       // Wróć do początku pętli.
