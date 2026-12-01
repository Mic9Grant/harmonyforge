<!-- © 2026 Danvion Michael Grant — all rights reserved -->
# Harmony Forge — feature status

**73 implemented ✅ · 42 partly implemented 🟡 · 185 on the roadmap ⬜** (of 300)

Features 1–250 are from the original design spec; 251–300 are the 50 auto-tune / pitch-correction features added for this build.


## Pitch Detection & Real-Time Audio Analysis (1–25)

1. 🟡 **Zero-Latency Monophonic Pitch Tracker** — YIN + full-rate refinement; latency is 40 ms, not sub-5 ms
2. ⬜ **Polyphonic Input Detection Mode**
3. 🟡 **Glottal Pulse Phase-Locking** — pitch marks snapped to glottal-pulse peaks
4. 🟡 **Adaptive Voiced/Unvoiced/Silence (VUS) Classifier** — voiced/unvoiced/silence from YIN, gate and HF ratio
5. ✅ **Unvoiced Consonant Bypass**
6. ✅ **Sub-Harmonic & Octave Error Suppression** — median of last 3 estimates
7. 🟡 **Vibrato & Pitch-Bend Separation** — per-voice Flatten: follow or flatten lead inflection
8. ✅ **Input Noise Gate & Breath Threshold**
9. ✅ **Input High-Pass/Low-Pass Sidechain Filter** — 55 Hz HPF + 1.2 kHz LP on the detector only
10. 🟡 **Pitch Confidence Meter** — confidence shown in the UI, not as a mod source
11. ⬜ **Input Formant Envelope Extractor**
12. ⬜ **Transient & Onset Detector**
13. ⬜ **Micro-Pitch Drift Analyzer**
14. ⬜ **Breathiness & Harmonic-to-Noise Ratio (HNR) Estimator**
15. ⬜ **Input Gain Staging & Auto-Leveler**
16. ⬜ **Low-Latency Live Mode vs. Lookahead Studio Mode**
17. ⬜ **Sidechain Guide-Track Pitch Input**
18. ✅ **Fundamental Frequency Clamping**
19. ✅ **A4 Reference Calibration**
20. ⬜ **Real-Time Pitch-to-MIDI Output**
21. 🟡 **Sibilance Sensitivity Control** — Sibilance knob = sensitivity; band fixed at 5 kHz
22. ⬜ **Vocal Fry / Creaky Voice Stabilizer**
23. ✅ **Formant-Preserving Time-Domain Resampler** — TD-PSOLA is the main engine
24. ⬜ **Phase-Vocoder Spectral Engine**
25. ⬜ **Hybrid Transient-Spectral Crossfade Engine**

## Harmony Voice Engine & Pitch Generation (26–55)

26. ✅ **5-Voice Independent Architecture**
27. 🟡 **Per-Voice On/Off & Solo/Mute Switches** — On/off per voice; no separate solo
28. ✅ **Diatonic Interval Mode**
29. ✅ **Fixed Chromatic Shift Mode**
30. ⬜ **Chord-Aware Smart Voicing**
31. ⬜ **Voice Leading Smoothness Control**
32. ⬜ **Drop-2 & Drop-3 Jazz Voicing Algorithms**
33. ⬜ **Close vs. Open Harmony Spread**
34. ⬜ **Contrary Motion Generator**
35. ⬜ **Oblique / Pedal Tone Mode**
36. ✅ **Parallel Thirds/Sixths Pop Mode**
37. ✅ **Octave Doubling Above & Below**
38. ✅ **Fifths & Fourths Power-Harmony Mode**
39. 🟡 **Dynamic Passing-Tone Handling** — Glide smooths fast runs
40. ✅ **Note-Lock / Hold Freeze Pedal**
41. ✅ **Per-Voice Octave Offset**
42. ✅ **Per-Voice Fine Detune**
43. ✅ **Portamento / Glide Speed per Voice**
44. ✅ **Pitch Correction / Auto-Tune Strength per Voice**
45. ⬜ **Harmonic Tension / Extension Allowance**
46. ⬜ **Bass Root Reinforcement Mode**
47. ⬜ **Falsetto / Head-Voice Threshold Trigger**
48. ⬜ **Chest-Voice Weight Boost**
49. 🟡 **Unison Micro-Cluster Mode** — Unison interval + detune + choir
50. ⬜ **Call-and-Response Gate**
51. ⬜ **Pitch-Quantize Scale Snap Curve**
52. ⬜ **Harmony Interval Lock Range**
53. ⬜ **Automatic Range Wrapping**
54. ⬜ **Harmonic Inversion Selector**
55. 🟡 **Real-Time Scale & Chord Visualizer** — live pitch graph + note name per voice lane

## Scale, Chord & MIDI Control (56–85)

56. ✅ **Built-in Scale Library** — 14 scales incl. Gospel + Custom
57. ✅ **Custom 12-Tone Scale Editor**
58. ⬜ **Microtonal / Scala (.scl) Tuning Import**
59. ✅ **Live MIDI Note Input Mode** — up to 4 voices from held notes, highest first
60. ⬜ **MIDI Channel-Per-Voice Routing**
61. 🟡 **MIDI CC Automation Mapping** — automate/link any parameter with FL's own Link to controller
62. ⬜ **MIDI Pitch-Bend Wheel Support**
63. ⬜ **MIDI Sustain Pedal (CC64) Hold**
64. ⬜ **Internal Chord Progression Sequencer**
65. ⬜ **Chord Detection from Sidechain Audio**
66. ⬜ **Chord Detection Sensitivity & Smoothing**
67. ⬜ **Roman Numeral / Nashville Number Display**
68. ⬜ **Key-Switch Preset & Voicing Triggering**
69. ⬜ **DAW Host Tempo & Bar-Beat Sync**
70. ⬜ **Real-Time Chord Name Recognizer**
71. ⬜ **Auto-Key Detector**
72. ⬜ **Scale Degree Biasing**
73. ⬜ **Velocity-to-Harmony Dynamics**
74. ⬜ **Mod-Wheel (CC1) Choir Swell**
75. ⬜ **Aftertouch Vibrato Depth**
76. ⬜ **Song Section Snapshot Slots (A/B/C/D)**
77. ⬜ **Seamless Snapshot Crossfade**
78. ⬜ **MIDI File Drag-and-Drop Import**
79. ⬜ **MIDI File Export of Generated Harmonies**
80. ⬜ **Harmonic Rhythm Quantizer**
81. ⬜ **Relative Major/Minor Quick Toggle**
82. ⬜ **Slash-Chord / Alternate Bass Support**
83. ⬜ **Octave-Folded MIDI Voicing**
84. ⬜ **Smart Passing-Chord Filter**
85. ✅ **DAW Parameter Automation Lanes** — 86 parameters, all automatable

## Formant Shaping & Vocal Character (86–115)

86. ✅ **Independent Per-Voice Formant Shift**
87. ⬜ **Auto-Formant Pitch Compensation**
88. ⬜ **Vocal Tract Length Scaling (cm)**
89. ⬜ **Vowel Formant Morphing (A-E-I-O-U)**
90. ⬜ **Chest-to-Head Register Tilt**
91. ⬜ **Glottal Tension / Vocal Effort Control**
92. ⬜ **Breath & Air Noise Synthesizer**
93. ⬜ **Vocal Fry / Sub-Octave Grit Generator**
94. ⬜ **Nasal Resonance Notch/Boost**
95. ⬜ **Throat / Warmth Resonance (200–400 Hz)**
96. ⬜ **Singer's Formant Ring (2.8–3.2 kHz)**
97. ⬜ **Per-Voice Spectral Brightness / Tilt EQ**
98. ⬜ **Sibilance & De-Essing per Voice**
99. ⬜ **Plosive Softener**
100. ⬜ **Harmonic Saturation / Tube Warmth per Voice**
101. ✅ **Formant Preservation Lock** — PSOLA keeps formants up to +/-2 octaves
102. ⬜ **Formant Tracking Ratio (0%–100%)**
103. ⬜ **Vocal Age / Timbre Morph Macro**
104. ⬜ **Gender Archetype Presets per Voice**
105. ⬜ **Spectral Envelope Smoothing**
106. ⬜ **Breath-Onset Pre-Swell**
107. ⬜ **Consonant Attenuation Slider**
108. ⬜ **Per-Voice Pitch-Formant Link Matrix**
109. ⬜ **Whisper / Unvoiced Choir Mode**
110. 🟡 **Vocal Doubler Spectral Comb-Filter Prevention** — seeded per-singer detune, drift, delay and formant offsets
111. ⬜ **Dynamic Formant Modulation (LFO/Envelope)**
112. ⬜ **Air Band Exciter (10 kHz–16 kHz)**
113. ⬜ **Low-End Proximity Effect Simulator**
114. ⬜ **Per-Voice Microphone Coloration Models**
115. 🟡 **Formant Drift Humanizer** — seeded per-singer detune, drift, delay and formant offsets

## Humanization & Ensemble Physics (116–140)

116. 🟡 **Per-Voice Timing Offset / Delay** — 0-80 ms (laid-back only)
117. 🟡 **Dynamic Micro-Timing Drift** — seeded per-singer detune, drift, delay and formant offsets
118. 🟡 **Independent Vibrato Synthesizer per Voice** — synthetic vibrato on the lead; harmonies inherit it
119. ✅ **Vibrato Delay / Onset Ramp**
120. ⬜ **Lead Vibrato De-Correlation**
121. ⬜ **Pitch Scoop / Attack Inflection**
122. ⬜ **Phrase-End Pitch Fall-Off**
123. ⬜ **Dynamic Velocity / Volume Humanization**
124. ⬜ **Syllable Attack Softening**
125. ✅ **Loose vs. Tight Ensemble Macro**
126. 🟡 **Pitch Drift Memory (Intonation Wander)** — seeded per-singer detune, drift, delay and formant offsets
127. ⬜ **Breath-Length Fatigue Simulation**
128. ✅ **Random Seed Generator** — Seed knob
129. ⬜ **Lead-Following Expressivity Curve**
130. ⬜ **Transient Jitter Control**
131. ⬜ **Pitch Correction Speed Variance**
132. 🟡 **Unison Chorus Detune Spread** — seeded per-singer detune, drift, delay and formant offsets
133. ⬜ **Vowel Transition Smoothing**
134. 🟡 **Humanize Freeze / Loop Lock** — drift is deterministic per seed, not bar-locked
135. ⬜ **Micro-Panning Movement**
136. ⬜ **Ensemble Cohesion / Blend Glue**
137. ⬜ **Staccato Note Shortening**
138. ⬜ **Legato Overlap / Tail Extension**
139. ⬜ **Dynamic De-Synchronization on Loud Peaks**
140. ⬜ **Soloist vs. Section Behavior Toggle**

## Multi-Choir Styles & Ensemble Modeling (141–175)

141. ✅ **Multi-Voice Ensemble Multiplier (Up to 32 Virtual Singers)** — Choir Size 1-8x per voice
142. 🟡 **Gospel Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
143. 🟡 **Classical / Cathedral SATB Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
144. 🟡 **Modern Pop / R&B Stack Style** — available as a Style preset (voicing, spread, formants, reverb)
145. 🟡 **Barbershop Quartet Style** — available as a Style preset (voicing, spread, formants, reverb)
146. ⬜ **Balkan / Bulgarian Folk Choir Style**
147. ⬜ **Chamber / Madrigal Ensemble Style**
148. ⬜ **Gregorian / Monastic Chant Style**
149. 🟡 **Cinematic / Epic Trailer Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
150. 🟡 **Jazz Vocal Ensemble (Take 6 / Manhattan Transfer Style)** — available as a Style preset (voicing, spread, formants, reverb)
151. 🟡 **Indie / Folk Gang-Vocal Style** — available as a Style preset (voicing, spread, formants, reverb)
152. 🟡 **Soul / Motown Backing Trio Style** — available as a Style preset (voicing, spread, formants, reverb)
153. ⬜ **Reggae / Dub Harmony Trio Style**
154. 🟡 **Doo-Wop / 1950s Vocal Group Style** — available as a Style preset (voicing, spread, formants, reverb)
155. 🟡 **Celtic / Ethereal Ambient Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
156. ⬜ **Bossa Nova / Brazilian Vocal Group Style**
157. 🟡 **Rock / Arena Anthem Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
158. ⬜ **Afrobeats / Amapiano Vocal Chant Style**
159. ⬜ **Electronic / Vocoder-Choir Hybrid Style**
160. 🟡 **Children's / Youth Choir Style** — available as a Style preset (voicing, spread, formants, reverb)
161. ⬜ **Just Intonation Sweetener (Choir Mode)**
162. ⬜ **SATB Voice-Part Auto-Assigner**
163. ✅ **Choir Section Size Slider (4 to 32 Voices)** — 4 voices x 8 = 32 singers
164. ⬜ **Section Blend Balance (Soprano / Alto / Tenor / Bass)**
165. ⬜ **Vowel Unification Filter**
166. ⬜ **Choir Attack Swell Envelope**
167. ⬜ **Choir Release Tail / Breath Fade**
168. ⬜ **Sub-Bass Choir Octave Generator**
169. ⬜ **Angelic Air Shimmer Layer**
170. ⬜ **Virtual Stage Depth Placement**
171. ⬜ **Choir Mic Array Selector**
172. ⬜ **Ensemble Vibrato Sync vs. Async Control**
173. 🟡 **Choir Formant Spread Control** — Spread varies formants per sub-voice
174. ⬜ **Dissonance & Cluster Tension Optimizer**
175. ⬜ **Custom Choir Style Builder & Saver**

## Per-Voice Mixing, Stereo & Dynamics (176–210)

176. 🟡 **Per-Voice Volume Fader & dB Meter** — level only, no per-voice meter
177. ✅ **Per-Voice Stereo Pan Knob**
178. ⬜ **Binaural / Haas Psychoacoustic Panner**
179. ⬜ **Auto-Pan Spread Templates**
180. ✅ **Mid/Side Stereo Width Control (0%–200%)**
181. ⬜ **Mono Compatibility Bass-Anchor**
182. ✅ **Dry Lead vs. Wet Harmony Master Balance**
183. ⬜ **Lead-Priority Dynamic Ducker**
184. ⬜ **Per-Voice 4-Band Parametric EQ**
185. ⬜ **Master Harmony Bus EQ**
186. ⬜ **Per-Voice Optical / FET Compressor**
187. ⬜ **Master Choir Bus Glue Compressor**
188. ⬜ **Dynamic Spectral Masking Carve**
189. ⬜ **Multi-Output DAW Routing**
190. ⬜ **Phase Invert Switch per Voice**
191. ⬜ **Stereo Choir Chorus / Ensemble Modulator**
192. ⬜ **Vocal Slapback & Ping-Pong Tempo Delay**
193. 🟡 **Algorithmic & Convolution Reverb Engine** — algorithmic reverb (no convolution IRs)
194. ⬜ **Per-Voice Reverb & Delay Send Knobs**
195. ⬜ **Pre-Delay Sync & Distance Calculator**
196. ⬜ **Reverb Ducking / Sidechain Gate**
197. ⬜ **Analog Tape & Tube Saturation Stage**
198. ⬜ **Transient Designer (Attack / Sustain)**
199. 🟡 **Brickwall True-Peak Output Limiter** — instant-attack peak limiter at -0.3 dBFS, not true-peak
200. ⬜ **Input/Output Loudness Match (Auto-Gain)**
201. ⬜ **Solo-in-Place & Dim (-20 dB) Monitor Controls**
202. ⬜ **Voice Link Groups**
203. ⬜ **Frequency-Dependent Stereo Widener**
204. ⬜ **Per-Voice De-Plosive High-Pass Filter**
205. ⬜ **Sub-Harmonic Bass Enhancer**
206. ⬜ **Stereo Correlation / Phase Meter**
207. ⬜ **Dynamic Sibilance Bus Limiter**
208. ⬜ **L/R Channel Swap & Mid/Side Solo**
209. ⬜ **Preset Gain Trim**
210. ⬜ **Bypass with Trail / Dry-Through**

## UI, Workflow, Presets & Performance (211–250)

211. ⬜ **Interactive Virtual Stage Visualizer**
212. 🟡 **Real-Time Multi-Voice Pitch & Note Trail Graph** — lead input vs tuned curves
213. ⬜ **Real-Time Formant & Spectrum Analyzer**
214. ⬜ **Easy / Macro View vs. Advanced Deep-Edit View**
215. ⬜ **4 Assignable Performance Macro Knobs**
216. ⬜ **XY Pad Controller**
217. ⬜ **Vector Resizable HiDPI / Retina UI**
218. ⬜ **Dark, Light & High-Contrast Studio Themes**
219. ⬜ **A/B State Comparison & Copy/Paste**
220. ⬜ **Unlimited Undo / Redo History Stack**
221. ⬜ **Parameter Lock / Pinning**
222. 🟡 **Tag-Based Preset Browser** — 14 built-in styles; save your own with FL presets
223. ⬜ **Favorite Stars & Custom User Preset Folders**
224. ⬜ **Per-Voice Copy/Paste Settings**
225. ⬜ **Smart Randomizer with Safe Constraints**
226. 🟡 **Interactive Tooltip & DSP Manual Overlay** — tooltips with parameter names
227. ⬜ **Keyboard Shortcuts for Rapid Editing**
228. ⬜ **Zero-Latency Hardware Monitoring Mode**
229. ✅ **Automatic DAW Plugin Delay Compensation (PDC)**
230. ⬜ **Offline Bounce Ultra-Quality Oversampling (2x / 4x)**
231. ⬜ **Multi-Threaded SIMD / AVX2 / NEON DSP Optimization**
232. 🟡 **Dynamic Voice Allocation (CPU Saver)** — switched-off voices use no DSP
233. ✅ **Sample Rate Independence (44.1 kHz to 192 kHz)**
234. 🟡 **Cross-Platform Formats** — VST3 + AU + Standalone on Windows/macOS; no AAX
235. ⬜ **Preset Import/Export Bundle (.vhp)**
236. ⬜ **Quick-Start Vocal Type Calibration Wizard**
237. ⬜ **Modulation Matrix (8 Slots)**
238. ⬜ **Dual Tempo-Synced LFOs**
239. ⬜ **Envelope Follower Source**
240. 🟡 **Visual CPU & Latency Readout** — latency, DSP load, output peak
241. 🟡 **Double-Click Default Reset & Shift-Fine-Tune** — double-click reset via JUCE; no shift fine-tune
242. ✅ **Numeric Value Text Entry**
243. ✅ **Color-Coded Voice Lanes**
244. ⬜ **Chord Pad Trigger Bar**
245. ⬜ **Built-in Test Vocal Loop Auditioner**
246. ✅ **Live Tuner Display**
247. ⬜ **Safe-Mode Crash Recovery & State Auto-Save**
248. ⬜ **Customizable Default Startup Patch**
249. ⬜ **Scale & Chord Lock Indicator Badge**
250. ⬜ **Modular DSP Engine Bypass Switches**

## Auto-Tune / Pitch Correction (251–300) — new

251. ✅ **Retune Speed (0-400 ms)**
252. ✅ **Correction Amount (0-100 %)**
253. ✅ **Humanize: slower retune on sustained notes, fast on short ones**
254. ✅ **Flex-Tune: only correct notes sung close to the target**
255. ✅ **Natural Vibrato scaler (0 % removes, 100 % keeps, 200 % exaggerates)**
256. ✅ **Hard Tune (robot) one-click style**
257. ✅ **Key selector (all 12 keys)**
258. ✅ **Scale selector (14 scales + Custom)**
259. ✅ **Custom 12-note grid to add/remove target notes**
260. ✅ **MIDI target mode: sing into the notes you hold on a keyboard**
261. ✅ **Note Stability (hysteresis) to stop flicker between neighbouring notes**
262. ✅ **Lead Transpose (+/-12 st)**
263. ✅ **Lead Formant / throat shift (+/-12 st)**
264. ✅ **Formant-preserving correction (PSOLA)**
265. ✅ **Synthetic vibrato depth (0-100 c)**
266. ✅ **Synthetic vibrato rate (3-8 Hz)**
267. ✅ **Vibrato onset delay with 200 ms fade-in**
268. ✅ **Input range presets (Soprano / Alto / Tenor / Bass / Wide)**
269. ✅ **Tracking sensitivity (detector threshold + gate)**
270. ✅ **Live pitch graph: input vs tuned**
271. ✅ **Tuner with cents-off bar**
272. ✅ **Correction amount readout in cents**
273. ✅ **Tracking confidence readout**
274. ✅ **Auto-Tune on/off switch for the lead**
275. ✅ **Consonants and breaths pass through untouched**
276. ✅ **A4 reference 415-466 Hz**
277. ✅ **Octave-error suppression**
278. ✅ **Pitch-synchronous marks locked to glottal pulses**
279. ✅ **Latency reported to FL for plugin delay compensation**
280. ✅ **Sample-accurate MIDI target notes**
281. ✅ **MIDI target keeps the singer's octave**
282. ✅ **Clean onsets: correction starts already on target**
283. ⬜ **Draw/edit pitch curves graphically**
284. ⬜ **Separate slow-drift correction control**
285. ⬜ **Snap bias (nearest / up only / down only)**
286. ⬜ **Per-note retune speed**
287. ⬜ **Throat-length physical model**
288. ⬜ **Breath-preserving correction mode**
289. ⬜ **Auto-key detection for auto-tune**
290. ⬜ **Export corrected melody as MIDI**
291. ⬜ **Target pitch as an automation lane**
292. ⬜ **Low-latency tracking mode (under 10 ms)**
293. ⬜ **Offline high-precision studio mode**
294. ⬜ **Scala (.scl) scale import for auto-tune**
295. ✅ **Harmonies follow the tuned lead, not the raw pitch**
296. ✅ **Vibrato exaggeration up to 200 %**
297. ✅ **Correction skipped when tracking confidence is low**
298. ⬜ **Lead pitch hold**
299. ⬜ **Stereo-preserving correction (input is summed to mono)**
300. ✅ **Auto-tune style presets (Natural / Hard)**

<!-- © 2026 Danvion Michael Grant — all rights reserved -->
