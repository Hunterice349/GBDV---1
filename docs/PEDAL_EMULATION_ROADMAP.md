# План разработки эмуляций Pedal Skins

Исходная ветка с загруженными материалами: `feature/drive-pedal-skin-assets`.
Рабочая ветка интеграции: `feature/pedal-emulation-dsp-integration`.
Базовый коммит рабочей ветки: текущая вершина asset-ветки на момент создания.

## Правила безопасности

- Не изменять `main`, стабильную контрольную ветку и исходную asset-ветку.
- Не удалять и не перезаписывать оригинальные PNG и существующие скины.
- Не менять plugin identity, VST3 ID, CMake/JUCE target, существующие APVTS IDs и формат сохранения состояния без отдельной миграции и тестов.
- Сначала использовать уже существующие DSP-модули; не создавать дублирующие алгоритмы.
- Каждый новый DSP-модуль получает тесты на mono/stereo, крайние значения, NaN/Inf, sample rates 8/44.1/48/96/192 kHz, стабильность хвостов и bypass.
- CI green не считать доказательством FL Studio compatibility: точный VST3 артефакт должен быть проверен в FL Studio.

## Источник требований

RAR `Pedal Skins.rar` содержит 32 папки с устройствами, по одному PNG и TXT на каждую, плюс `Промт.txt` и папку `Провода`. TXT-файлы являются исследовательскими описаниями и проектными подсказками, а не гарантированными заводскими схемами. Любые спорные цифры, схемы и модели ревизий нужно сверять с официальными мануалами, схемами и референс-записями. Нельзя обещать «точную копию» там, где оригинальная схема закрыта или описание само помечает данные как предположительные.

## Инвентарь устройств из архива

| Папка / скин | Устройство, указанное в TXT | Основная функция | Примечание для реализации |
|---|---|---|---|
| ADSR | Pigtronix Attack Sustain | Envelope swell, sustain, decay | Side-chain envelope, retrigger, attack/decay, harmonics, high boost, blend |
| AMP | NUX Amp Academy NGS-6 | Amp modeller + cabinet/IR + effects | Большой отдельный этап; модели предусилителя/power amp, tone stack, sag, IR и сцены |
| Amp Bass | Tech 21 SansAmp Bass Driver DI | Bass preamp / amp-in-a-box / DI | Отдельный bass voicing, drive, blend, EQ, presence; сверить ревизию V1/V2 |
| Autotune | MOOER Autuner MVP1 | Vocal pitch correction + delay/reverb | Нужен микрофонный/вокальный тракт; не сводить к гитарному pitch effect |
| Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit | AiTone AT-03 Modulation | Мульти-модуляция, 11 режимов | Один скин, несколько DSP-режимов: vibra, phase, trem, flange, chorus, rotary, liquid, auto-wah, stutter, ring, low-bit |
| Compressor | Warm Audio Pedal76 | FET compressor | Attack/release, ratio, input/output, GR meter; трансформаторные/FET детали только после проверки |
| Delay | BOSS DD-8 | Digital delay | 11 режимов в описании; stereo delay, feedback filtering, tap, carryover |
| Delay 2 | BOSS DD-200 | Multi-mode digital delay | 12 режимов и looper в описании; сложный отдельный этап |
| Distortion | AFOT Metal / Muff Top Boost Distortion | High-gain distortion | Описание указывает на Muff-подобную структуру и Top Boost; оригинальная схема не подтверждена |
| Drive | Empress Effects Drive | Advanced overdrive/distortion | Gain staging, pre/post EQ, 5 voicings, parallel blend, boost/gate |
| Drive 2 | Ibanez TS9 Tube Screamer | Mid-focused overdrive | Op-amp clipping, feedback tone network, tone/drive/level |
| Drive 3 | Wampler Tumnus | Klon-style transparent overdrive | Parallel clean path, gain-dependent blend, treble and output |
| EQ | MXR Six Band EQ M109S | 6-band graphic EQ | Six peaking bands, slider gains, level; Q and exact curves require verification |
| Exsp 1 | Electro-Harmonix Freeze Sound Retainer | Freeze / sustain | Capture-and-hold granular texture; not a conventional looper |
| Filter | Moog Moogerfooger MF-101 Lowpass Filter | Moog ladder low-pass + envelope follower | Resonance, cutoff, envelope amount, drive; CV concepts map to modulation sources |
| Fuzz | Dunlop Fuzz Face Mini | Classic transistor fuzz | Two-stage nonlinear model, guitar-volume cleanup and input interaction are important |
| Fuzz 2 | Electro-Harmonix Soul Food | Klon-inspired overdrive/boost | Несмотря на имя папки Fuzz, это overdrive, не fuzz |
| Fuzz 3 | Electro-Harmonix Nano Big Muff Pi | Big Muff-style fuzz | Sustain, passive tone stack, volume; distinct from Fuzz Face |
| Harmonaiser | MOOER Harmonier MVP2 | Vocal harmonizer | Pitch detection, key/scale, harmony voices, vocal input path |
| Looper | MOOER Loopation MVP3 | Looper + drum machine | Buffer recording, overdub, sync, multiple tracks; large memory/transport scope |
| Octo Fuzz | MXR BFG07/BFGO7 Octavio Fuzz (название в TXT неуверенное) | Octave-up fuzz + graphic EQ | Проверить точную модель: в описании прямо отмечена неопределённость маркировки |
| Pitcher | Electro-Harmonix Pitch Fork+ | Polyphonic pitch shifter | Two voices, intervals/detune, blend, presets; latency/quality critical |
| Reverb | BOSS RV-6 | Multi-algorithm reverb | Room/Hall/Plate/Spring/Dynamic/Shimmer/+Delay и другие режимы по описанию |
| Reverb 2 | BOSS RV-500 | Dual reverb workstation | 21 algorithms / dual engine / delay; очень большой DSP объём |
| Reverb 3 | Strymon BigSky MX | Dual-engine flagship reverb | 12 machines, dual engine, IR/long tails; отдельный поздний этап |
| Ring Modulator | Moog MF-102 Moogerfooger | Ring mod + LFO | Carrier oscillator, frequency range, LFO, drive, mix |
| Synth FX | BOSS SY-1 | Polyphonic guitar synthesizer | Polyphonic pitch tracking and subtractive synthesis; отдельный сложный модуль |
| Tremolo | BOSS SL-2 Slicer | Rhythmic slicer / pattern gate | Это slicer, а не обычное tremolo; pattern engine, tempo, stereo patterns |
| Tuner | BOSS TU-3 | Chromatic tuner / mute | Tuning analysis and display; tuner mode must mute or route signal deliberately |
| Vocoder 1 | BOSS VO-1 | Vocoder / talkbox-style processor | Requires independent modulator (mic/sidechain) and carrier (instrument) paths |
| Vocoder 2 | Moog MF-107 FreqBox | Pitch-tracked VCO / FM / hard sync | Несмотря на имя папки Vocoder 2, это FreqBox, не вокодер |
| Wah-Wah | Dunlop Cry Baby GCB-95 | Inductor-style wah | Expression/treadle-controlled resonant band-pass sweep |
| Провода | Low-profile patch cable | Accessory, not an audio effect | Не добавлять в DSP-каталог |

## Текущее состояние кода на asset-ветке

По проектной документации и CMake:
- Каталог эффектов содержит 20 записей в 9 категориях.
- 13 DSP-индексов уже заведены в signal chain: Overdrive, Fuzz, Hard Clip, Amp/Dual Cabinet, Chorus, Phaser, Ring Modulator, Flanger, Tremolo, Vibrato, Delay, Parametric EQ, Compressor.
- 7 записей каталога отмечены как planned: Reverb, Stereo Width, Vocal Pitch, Vocal Formant, Vocoder, Noise Reduction, Limiter.
- Существуют отдельные реализации Overdrive, Fuzz, Chorus, Hard Clip, Pedal Modulation, Cabinet, Parametric EQ и Compressor.
- Уже встроены 8 основных pedal artworks (Amp, Delay, Drive, EQ, Fuzz, Modulation, Reverb, Ring Modulator); skin library отдельно содержит 114 пользовательских artwork entries.
- Проектный continuity-документ фиксирует 10 chain slots, 10 footswitches, APVTS/state restoration и существующие UI workspaces. Эти части нельзя ломать ради добавления новых педалей.

## Несоответствия, которые нужно сохранить явно

1. Названия папок не всегда совпадают с реальным типом устройства: Fuzz 2 = Soul Food overdrive; Vocoder 2 = Moog FreqBox; Tremolo = Boss SL-2 Slicer.
2. «Провода» — аксессуар, не DSP-эффект.
3. Один скин AiTone содержит 11 режимов, а не 11 отдельных педалей.
4. AMP, AMP Bass, Autotune, Harmonaiser, Looper, Pitch Fork+, SY-1, Vocoder и FreqBox требуют отдельного маршрута/архитектуры; их нельзя имитировать простым waveshaper.
5. Закрытая схема или неустановленная ревизия означает, что возможна качественная tonal emulation, но не подтверждённая компонентная копия.

## Предлагаемый порядок реализации

### Stage 0 — Baseline audit
- Получить текущий commit, полный список файлов, актуальный workflow и артефакт.
- Сверить EffectRegistry, APVTS layout, цепочку DSP, footswitch/bypass и UI attachments.
- Зафиксировать неизменяемые идентификаторы параметров и state schema.
- Сверить каждый TXT с официальным мануалом/схемой и sound demos; отметить confidence per claim.

### Stage 1 — Skin-to-engine mapping
- Сопоставить 32 устройства с 20 текущими каталоговыми записями и 13 DSP modules.
- Добавить metadata для каждого pedal: original model, family, source description, available DSP, control map, confidence.
- Не добавлять в цепь эффект со статусом implemented, пока он не имеет реального DSP и тестов.
- Подключать изображения через существующий оптимизатор, сохраняя originals и лимит размера VST3.

### Stage 2 — Reuse and finish existing DSP
- Сначала проверить и закончить mapping уже существующих Drive/Overdrive, Fuzz, Hard Clip, EQ, Compressor, Delay, Modulation, Ring Mod и Amp/Cab.
- Реализовать отдельные voicings для TS9, Empress Drive, Tumnus, Soul Food, Big Muff, Fuzz Face и AFOT Metal; не считать их одним и тем же эффектом.
- Сохранить шесть параметрических энкодеров/навигацию и десять chain slots, если нет отдельного согласованного UI-проекта.

### Stage 3 — Medium-scope DSP additions
- Wah/Filter, ADSR envelope, Freeze, Reverb RV-6, stereo width, limiter/noise reduction.
- Для AiTone — один multi-mode module с 11 режимами.
- Для SL-2 — отдельный rhythm slicer/pattern gate, не переименовывать в обычный tremolo.

### Stage 4 — Advanced DSP
- DD-200/RV-500/BigSky MX: многорежимные delay/reverb engines.
- Pitch Fork+, Autotune, Harmonier, FreqBox, SY-1, VO-1: pitch, synthesis and vocoder architecture.
- Looper/drum machine: transport, memory, synchronization and thread-safe recording.
- AMP and Amp Bass: amp/cab models, tone stack, IR convolution, sag, cabinet/mic architecture.

### Stage 5 — UI integration and validation
- Каждый скин остаётся оригинальным; интерактивные knobs, switches, LEDs и footswitches располагаются по реальному artwork.
- Каждый control обязан менять конкретный DSP-параметр; не оставлять декоративные элементы.
- Проверять state restore, automation, mono/stereo, bypass, denormals, finite output, CPU and latency.
- Windows x64 Release VST3 + все CTest + pluginval strictness 5 + package-size/AV scan.
- После CI пользователь тестирует тот же артефакт в FL Studio. Только после этого отмечать эффект как user-tested.

## Ограничения точности

Текстовые описания архива — исходные подсказки, но в них встречаются неуверенные определения модели, ориентировочные значения и противоречивые утверждения. Для каждой педали будет отдельная карта:
- подтверждено официальным мануалом/производителем;
- подтверждено схемой/разбором;
- оценка по слуховым референсам;
- предположение из TXT, требует проверки.

До завершения этой проверки не обещать математически/электрически точную копию оригинала. Цель — максимально близкая, измеряемая и проверяемая эмуляция без выдуманных характеристик.
