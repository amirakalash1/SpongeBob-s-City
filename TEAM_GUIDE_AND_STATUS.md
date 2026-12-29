# دليل الفريق وحالة المشروع الكاملة — Bikini Bottom 3D (`SpongeBob-s-City`)

هذا الملف هو المرجع الرسمي لفريق الـ **5 طلاب** (مادة البيانيات الحاسوبية — جامعة دمشق 2026–2027، الخيار الثاني: بيئة قاع المحيط / مدينة سبونج بوب). تم فحص كل ملفات `src/` فعلياً على القرص قبل كتابة هذا التقرير، دون أي افتراضات.

---

## القسم 1: ملخص الجاهزية وتقسيمة الـ 5 طلاب (Zero-Conflict Matrix)

### هل بنية المشروع الحالية جاهزة لـ 5 طلاب بدون إضافة ملفات جديدة؟
**نعم، جاهزة 100% بدون إضافة أو تعديل أي ملف `.cpp` أو `.h`!**
نتائج فحص التعارضات (Zero-Conflict Audit):
- **Cross-zone `#include`s:** **صفر (0)** — كل منطقة تستورد الهيدر الخاص فيها فقط (`HousesZone.h`، `KrustyKrabZone.h`، `ParkZone.h`، `HarborZone.h`).
- **توازن OpenGL Stacks:** **`51` `glPushMatrix` / `51` `glPopMatrix`** و **`37` `glPushAttrib` / `37` `glPopAttrib`** (صفر تسريب حالة / صفر خطأ `1283 GL_STACK_OVERFLOW`).
- **توزيع الإضاءة (`GL_LIGHT0`–`GL_LIGHT6`):** صفر تضارب، وهناك تحقق تلقائي داخل `LightingManager::registerZoneLight()` ينبّه فوراً لو أي منطقتين حاولوا ياخدوا نفس الخانة. (`GL_LIGHT7` متروك احتياطياً).
- **الثوابت المشتركة (`Config.h`):** فقط إحداثيات مراكز المناطق (`ZONE1_CENTER`–`ZONE4_CENTER`) ومدى التفاعل (`INTERACT_RANGE`) موجودة فيها، فلا يحتاج الطلاب 1–4 لتعديل `Config.h` أبداً.
- **ملاحظة مهمة لتفادي تعارض الصور والأصوات (Assets):** حالياً مجلد `assets/` **غير موجود على القرص بعد**، وبعض أسماء الصور مشتركة بين أكثر من منطقة (`wood.png`, `metal.png`, `rock.png`, `interior_wall.png`, `door_open.wav`). لذلك أي صورة أو صوت جديد يضيفه الطالب 1–4 يفضّل يسميه ببادئة منطقته (`z1_...`, `z2_...`, `z3_...`, `z4_...`)، بينما تبقى الملفات المشتركة تحت إدارة **الطالب 5**.
- **ملاحظة Git:** حالياً مجلد `.git` وملف `.gitignore` غير منشأين بعد — على القائدة (الطالب 5) تهيئة المستودع وإضافة `.gitignore` يستثني `.vs/`, `Debug/`, `x64/`, و `SpongeBob-s-City/` (مجلد المخرجات المتداخل) قبل أول Push.
- **حالة البناء:** **صفر ملفات كود تم تعديلها في هذا الفحص.** آخر بناء `x86` (`/std:c++17`, Visual Studio 2026) نظيف تماماً: **0 أخطاء، 0 تحذيرات، 0 `glGetError()`**.

### مصفوفة توزيع العمل على الـ 5 طلاب

| الطالب والدور | المنطقة والمساحة (الإحداثيات) | الملفات المسموح يعدّلها فقط (Exclusive Files) | الإضاءة المخصصة (`GL_LIGHTx`) | بادئة الصور والأصوات الخاصة فيه (`assets/...`) | اسم البرانش (`Git Branch`) |
|---|---|---|---|---|---|
| **Student 1** — مطوّر منطقة البيوت | `Zone1_Houses` — الشمال الغربي `X ∈ [-100, 0], Z ∈ [0, 100]`، المركز `(-50, 0, 50)` | `src/Zones/Zone1_Houses/HousesZone.h`<br>`src/Zones/Zone1_Houses/HousesZone.cpp` | `GL_LIGHT1` (Point — دافئة صفراء/برتقالية) | `assets/textures/pineapple.png`, `assets/textures/z1_*`<br>`assets/audio/zone1_interior.wav`, `assets/audio/z1_*` | `feature/student1-houses` |
| **Student 2** — مطوّر مطعم مقرمش سلطع | `Zone2_KrustyKrab` — الشمال الشرقي `X ∈ [0, 100], Z ∈ [0, 100]`، المركز `(50, 0, 50)` | `src/Zones/Zone2_KrustyKrab/KrustyKrabZone.h`<br>`src/Zones/Zone2_KrustyKrab/KrustyKrabZone.cpp` | `GL_LIGHT2` (Point — بيضاء ساطعة للمطعم) | `assets/textures/krusty_krab_exterior.png`, `assets/textures/kitchen_tile.png`, `assets/textures/z2_*`<br>`assets/audio/zone2_cooking.wav`, `assets/audio/z2_*` | `feature/student2-krusty-krab` |
| **Student 3** — مطوّر حديقة قناديل البحر | `Zone3_JellyfishPark` — الجنوب الغربي `X ∈ [-100, 0], Z ∈ [-100, 0]`، المركز `(-50, 0, -50)` | `src/Zones/Zone3_JellyfishPark/ParkZone.h`<br>`src/Zones/Zone3_JellyfishPark/ParkZone.cpp` | `GL_LIGHT3` (Point — زرقاء/بيضاء باردة) | `assets/textures/coral.png`, `assets/textures/jellyfish.png`, `assets/textures/z3_*`<br>`assets/audio/zone3_jellyfish.wav`, `assets/audio/z3_*` | `feature/student3-jellyfish-park` |
| **Student 4** — مطوّر الميناء والغواصة | `Zone4_Harbor` — الجنوب الشرقي `X ∈ [0, 100], Z ∈ [-100, 0]`، المركز `(50, 0, -50)` | `src/Zones/Zone4_Harbor/HarborZone.h`<br>`src/Zones/Zone4_Harbor/HarborZone.cpp` | `GL_LIGHT4` (Point — فانوس الرصيف)<br>`GL_LIGHT5` (Point — داخل الغواصة)<br>`GL_LIGHT6` (Spotlight — كشاف مقدمة الغواصة) | `assets/textures/submarine_hull.png`, `assets/textures/z4_*`<br>`assets/audio/zone4_submarine.wav`, `assets/audio/z4_*` | `feature/student4-harbor` |
| **Student 5 (Lead)** — العالم، الصاروخ، النواة ودمج GitHub | كامل قاع البحر `[-100, 100] × [-100, 100]`، الساحة الوسطى والصاروخ `(0, 1.2, 0)` | `src/main.cpp`<br>`src/Core/*`<br>`src/World/*` (`Terrain`, `SineRocket`, `WorldManager`)<br>`SpongeBob-s-City.vcxproj` | `GL_LIGHT0` (Directional — ضوء الشمس تحت الماء) + `GL_EXP2` Fog | `assets/textures/sand.png`, `rocket.png`, والمشترك: `wood.png`, `metal.png`, `rock.png`, `interior_wall.png`<br>`assets/audio/ambient_underwater.mp3/.wav`, `rocket_launch.wav`, `door_open.wav` | `feature/student5-world-core` *(أو الدمج على `main`)* |

> **قائمة الممنوعات (DO NOT TOUCH) للطلاب 1–4:**
> - **ممنوع** تعديل `src/main.cpp`
> - **ممنوع** تعديل `src/World/WorldManager.h/.cpp` أو `Terrain` أو `SineRocket`
> - **ممنوع** تعديل أي ملف داخل `src/Core/` (بما فيه `Config.h`, `Camera`, `LightingManager`, `TextureManager`, `AudioManager`, `PrimitiveDrawer`, `CollisionManager`, `ObjModelLoader`)
> - **ممنوع** تعديل مجلد أي طالب ثاني داخل `src/Zones/` أو عمل `#include` لملفه
> - **ممنوع** تعديل `SpongeBob-s-City.vcxproj`, `*.filters`, `*.slnx`, `packages.config`, `Libs/`, أو `packages/`
> - **ممنوع** حذف `glPushMatrix()`/`glPopMatrix()` أو `glPushAttrib()`/`glPopAttrib()` أو كسر توازنهم
> - **ممنوع** استدعاء `glNewList()` داخل دالة فيها `glNewList()` شغّالة (استخدم دائماً `PrimitiveDrawer::drawCube/Sphere/Cylinder/Cone` لأنها محمية بـ `GL_LIST_INDEX`)
> - **ممنوع** استخدام مجسمات `.obj` كاملة للمباني أو الغرف (فقط للقطع الزخرفية الصغيرة مثل كرسي، مصباح، سمكة، برغر)

---

## القسم 2: دليل كل طالب بالتفصيل (5 أقسام مستقلة)

### Student 1 — منطقة البيوت (`Zone1_Houses`)

1. **ملفاتك:**
   - `src/Zones/Zone1_Houses/HousesZone.h`
   - `src/Zones/Zone1_Houses/HousesZone.cpp`

2. **شرح الكود الموجود حالياً عندك:**
   - الكلاس `HousesZone : public IZone`.
   - `init()`: بيحمّل الصور (مع fallback إجرائي تلقائي)، يسجّل `GL_LIGHT1`، يضيف AABBs للجدران الخارجية + الجدار الفاصل + باب الأناناس الديناميكي (`doorColliderId`) + صخرة باتريك + بيت شفيق، ويستدعي دوال البناء.
   - `buildExterior()`: يبني الممر الحجري، حوضي الزرع، أركان وتضليع الأناناس، القبة، تاج الأوراق (15 مخروط بطبقتين)، المدخنة، إطارات النوافذ المفرغة (`hollow frames`)، وإطار الباب الفولاذي.
   - `buildInterior()`: يبني غرفتين قابلتين للمشي مع **فتحات حقيقية للنوافذ** (تم فصل الجدران الخارجية وبطانة الجدار الداخلي حول النوافذ الـ 3):
     - غرفة المعيشة: سجادة دائرية، أريكة، كرسي أحمر، طاولة خوذة الغوص، تلفاز بهوائي، فانوس سقف.
     - غرفة النوم: سرير ببطانية ووسادة ولوح رأسي، طاولة جانبية، لوحة جدارية، إطار المرآة، طبق غاري.
   - `buildNeighbors()`: يبني **صخرة باتريك** عند `(-76, 0, 50)` مع هوائي خشبي، و**رأس شفيق (Moai)** عند `(-24, 0, 50)` مع أنف وحاجب وأذنين وعينين مضيئتين وباب.
   - `update(float deltaTime)`: يحرّك فتح/إغلاق الباب الفولاذي (`doorAngle`) والستائر (`curtainSlide`).
   - `renderOpaque()`: يرسم القوائم الـ 3 + الباب المتحرك + المصباح التفاعلي + الستائر التفاعلية.
   - `renderMirrors()`: مرآة مستوية (`PrimitiveDrawer::drawPlanarMirror`) في غرفة النوم باتجاه `+Z`.
   - `renderTransparent()`: ألواح زجاج رقيقة شفافة (`alpha = 0.36`) داخل فتحات النوافذ الـ 3.
   - `handleInput(const Camera&)`: يتفاعل مع مفتاح `'E'` (فتح/إغلاق الباب + تشغيل/إيقاف صوت الداخل، تشغيل/إطفاء مصباح النوم بتغيير لون/شدة `GL_LIGHT1`، فتح/إغلاق الستائر).

3. **وين وكيف بتعدّل بقسمك:**
   - لتطوير شكل الأناناس الخارجي: `buildExterior()`.
   - لتعديل الأثاث وتفاصيل الغرفتين: `buildInterior()`.
   - لتطوير صخرة باتريك وبيت شفيق (أو إضافة داخلية إلهم): `buildNeighbors()` + تعديل `neighborColliderIds` في `init()` حتى يصير الدخول متاح.
   - لإضافة حركة أو تفاعل جديد: `update()` و `handleInput()`.
   - لإضافة نوافذ شفافة إضافية: `renderTransparent()`.
   - لربط مجسمات `.obj` صغيرة اختيارية: ابحث عن `[EXTERNAL MODEL SLOT: Z1_ARMCHAIR_PROP]` و `[EXTERNAL MODEL SLOT: Z1_LAMP_PROP]` وفعّلهم بعد وضع الملفات في `assets/models/`.

4. **مهامك المتبقية لتغطية متطلبات المشروع:**
   - [ ] إضافة داخلية بسيطة (ولو غرفة وحدة قابلة للدخول بباب تفاعلي) لـ **صخرة باتريك** و/أو **رأس شفيق** لتعزيز شرط "Exterior & Interior لكل البيوت".
   - [ ] إضافة تحسينات خارجية للحي (صناديق بريد، سياج منخفض، أعشاب بحرية، أصداف) داخل `X ∈ [-100, 0], Z ∈ [0, 100]`.
   - [ ] تحسين `renderMirrors()` ليعكس العناصر المتحركة (الباب والستائر والمصباح) وليس فقط `interiorDisplayList` الثابت.
   - [ ] إضافة `glMaterialfv` (مثلاً `GL_SHININESS` و `GL_SPECULAR`) للمعادن والمدخنة والزجاج مقابل الأثاث الخشبي.
   - [ ] فصل أولوية `if / else if` في `handleInput()` أو تقليل `INTERACT_RANGE` محلياً للباب حتى لا يمنع تشغيل المصباح/الستائر لو اللاعب قريب من الاثنين.
   - [ ] توفير الصور والأصوات الخاصة فيك (`pineapple.png`, `zone1_interior.wav`, أو ملفات `z1_*`) وإضافة صور/لقطات شاشة لمنطقتك للتقرير.

---

### Student 2 — مطعم مقرمش سلطع والساحة (`Zone2_KrustyKrab`)

1. **ملفاتك:**
   - `src/Zones/Zone2_KrustyKrab/KrustyKrabZone.h`
   - `src/Zones/Zone2_KrustyKrab/KrustyKrabZone.cpp`

2. **شرح الكود الموجود حالياً عندك:**
   - الكلاس `KrustyKrabZone : public IZone`.
   - `init()`: يحمّل الخامات (`krusty_krab_exterior.png`, `wood.png`, `kitchen_tile.png`, `metal.png`)، يسجّل `GL_LIGHT2` (إضاءة بيضاء فلورسنت)، يضع 7 جدران AABB + باب المطبخ الديناميكي عند `(50, 0, 42)`.
   - `buildExterior()`: مبنى فخ جراد البحر (`X ∈ [40, 60], Z ∈ [34, 58]`) بأضلاع سقف مقوّسة، رايات ملونة على السطح، شعار المرساة، لوحة الصدفة العملاقة أمام المطعم، وفتحات حقيقية للنوافذ البانورامية الأمامية.
   - `buildDiningArea()`: 4 طاولات برميل/عوامة مع كراسيها، كاونتر الكاشير على شكل قارب مع جرس وصندوق محاسبة، لوحة منيو `Galley Grub`، وجدار المطبخ مع نافذة طلبات مفرّغة + إطار المرآة.
   - `buildKitchen()`: خلف الباب `(50, 0, 42)` — أرضية بلاط شطرنجي، شواية معدنية وشفّاط و3 قطع كرابي باتي وملعقة، طاولة تحضير وكاتشب وخردل، رفوف جدارية وعلب صلصة.
   - `update(float deltaTime)`: يحرّك باب المطبخ (`'E'`)، وبابي الدخول المزدوجين تلقائياً عند الاقتراب، ويشغّل صوت الشواء عند فتح باب المطبخ أو الاقتراب منه.
   - `renderOpaque()`: يرسم القوائم الـ 3 + الأبواب المزدوجة المتحركة + باب المطبخ المتحرك.
   - `renderMirrors()`: مرآة جدارية ديكورية في صالة الطعام باتجاه `-X`.
   - `renderTransparent()`: النوافذ البانورامية الأمامية + زجاج نافذة تمرير الطلبات.
   - `handleInput(const Camera&)`: `'E'` لفتح/إغلاق باب المطبخ وتفعيل/تعطيل `kitchenDoorColliderId` + تشغيل صوت `door_open.wav`.

3. **وين وكيف بتعدّل بقسمك:**
   - لتطوير الساحة الخارجية (Plaza) أمام المطعم: `buildExterior()`.
   - لإضافة تفاصيل صالة الطعام (كراسي، أطباق، صواني، زينة بحرية، لوحات): `buildDiningArea()`.
   - لتطوير المطبخ (ثلاجة، مغسلة، مكتب مستر سلطع، أنابيب بخار): `buildKitchen()`.
   - لتطوير حركة الزوار أو شعلات الشواية: `update()` و `renderOpaque()`.
   - لتفعيل `.obj` صغيرة اختيارية: ابحث عن `[EXTERNAL MODEL SLOT: Z2_KRABBY_PATTY_PROP]` و `[EXTERNAL MODEL SLOT: Z2_BARREL_CHAIR_PROP]`.

4. **مهامك المتبقية لتغطية متطلبات المشروع:**
   - [ ] إضافة **ساحة خارجية حقيقية (Outdoor Plaza)** أمام المطعم ضمن `X ∈ [0, 100], Z ∈ [0, 100]` (بلاط ساحة، مقاعد، مظلات، أعمدة إنارة تزيينية، صخور/أشجار مرجانية حول المطعم، وحتى مجسم Chum Bucket صغير في البعيد لو تحب!).
   - [ ] إضافة تفاصيل أكثر للمطبخ (خزانة/وصفة الكرابي باتي السرية، مغسلة، دخان/بخار شفاف خفيف فوق الشواية في `renderTransparent()`).
   - [ ] تحسين `renderMirrors()` ليعكس باب الدخول/المطبخ المتحرك واللاعب/المشاهد الديناميكية.
   - [ ] إضافة `glMaterialfv` لتمييز لمعان الستينلس ستيل (الشواية والكاشير) عن الخشب المطفي.
   - [ ] التحقق من عدم تشغيل `zone2_cooking.wav` وتكرار استدعائه إذا ابتعد اللاعب (تعديل منطق الإيقاف عند البعد > 14 مثلاً، وليس فقط عند إغلاق الباب).
   - [ ] تجهيز الصور والأصوات الخاصة (`krusty_krab_exterior.png`, `kitchen_tile.png`, `zone2_cooking.wav`, أو `z2_*`) ولقطات شاشة لمنطقتك للتقرير.

---

### Student 3 — حديقة قناديل البحر والشعاب المرجانية (`Zone3_JellyfishPark`)

1. **ملفاتك:**
   - `src/Zones/Zone3_JellyfishPark/ParkZone.h`
   - `src/Zones/Zone3_JellyfishPark/ParkZone.cpp`

2. **شرح الكود الموجود حالياً عندك:**
   - الكلاس `ParkZone : public IZone`.
   - `init()`: يحمّل الخامات (`rock.png`, `coral.png`, `interior_wall.png`, `jellyfish.png`, `wood.png`, `metal.png`)، يسجّل `GL_LIGHT3`، يضيف AABBs لـ 5 تشكيلات صخرية + قاعدة دولاب الملاهي + جدران غرفة التحكم عند `(-45, 0, -55)` + بابها عند `(-40, 0, -55)` باتجاه `+X`، ويهيئ **14 قنديل بحر** بموجات جيبية مستقلة.
   - `buildParkElements()`: مسار حجري، لافتة خشبية، 5 صخور متعددة الفصوص، 8 شعاب مرجانية متفرعة (زهري/برتقالي/بنفسجي)، و4 شقائق نعمان بحرية.
   - `buildFerrisBase()` + `renderFerrisWheel()`: دولاب ملاهي مائي دوّار عند `(-68, 0, -34)` مع 6 مقصورات ملونة تبقى أفقية أثناء الدوران (`counter-rotation`).
   - `buildControlRoom()`: محطة مراقبة مغلقة (`10×8×10`) مع نافذة مراقبة غربية حقيقية مفرغة مطلّة على قناديل البحر، أجهزة تحكم وشاشات مضيئة، إطار مرآة، وهوائي رادار فوق السقف.
   - `renderSwayingKelp()`: 6 نباتات عشب بحري تتمايل بحركة جيبية.
   - `update(float deltaTime)`: يحرّك قناديل البحر، دولاب الملاهي، الباب، ويشغّل/يوقف صوت **طنان القناديل تلقائياً حسب القرب** عبر قناة `zone_loop` (`dist < 38` تشغيل، `dist > 42` إيقاف).
   - `renderMirrors()`: مرآة غرفة التحكم على الجدار الشمالي باتجاه `-Z`.
   - `renderTransparent()`: زجاج نافذة المراقبة + 14 قنديل بحر شبه شفاف (جرس + 4 مجسات متمايلة).
   - `handleInput(const Camera&)`: `'E'` لفتح/إغلاق باب غرفة التحكم مع `door_open.wav`.

3. **وين وكيف بتعدّل بقسمك:**
   - لإضافة ألعاب مائية أو شعاب/صخور إضافية: `buildParkElements()` و `renderOpaque()`.
   - لتطوير غرفة التحكم من الداخل (كراسي، خرائط، شباك تذاكر): `buildControlRoom()`.
   - لتعديل حركة/عدد/ألوان القناديل: مصفوفة `jellyCoords` في `init()` و `updateJellyfish()` و `renderTransparent()`.
   - لتفعيل `.obj` صغيرة اختيارية: `[EXTERNAL MODEL SLOT: Z3_CORAL_PROP]` و `[EXTERNAL MODEL SLOT: Z3_FISH_PROP]`.

4. **مهامك المتبقية لتغطية متطلبات المشروع:**
   - [ ] إضافة **لعبة مائية ثانية** (مثلاً دوّامة/Carousel أو أرجوحة قناديل أو زحليقة أنبوبية شفافة) حتى تصير الحديقة غنية كـ Amusement Park حقيقي.
   - [ ] ترتيب القناديل الشفافة **من الأبعد للأقرب (Back-to-Front Sorting)** بالنسبة لموقع الكاميرا داخل `renderTransparent()` لمنع تداخل الألفا بين قنديلين.
   - [ ] إضافة أسماك صغيرة سابحة باليد (أو تفعيل `Z3_FISH_PROP`) وفقاعات هواء متصاعدة من الشعاب المرجانية.
   - [ ] تحسين `renderMirrors()` ليعكس الباب المتحرك وشكل خارجي مبسط من القناديل المطلة من النافذة.
   - [ ] إضافة تفاصيل أكثر داخل غرفة التحكم (كرسي مشغّل، مكتب تذاكر، رف أجهزة).
   - [ ] تجهيز الصور والأصوات الخاصة (`coral.png`, `jellyfish.png`, `zone3_jellyfish.wav`, أو `z3_*`) ولقطات شاشة لمنطقتك للتقرير.

---

### Student 4 — الميناء والغواصة (`Zone4_Harbor`)

1. **ملفاتك:**
   - `src/Zones/Zone4_Harbor/HarborZone.h`
   - `src/Zones/Zone4_Harbor/HarborZone.cpp`

2. **شرح الكود الموجود حالياً عندك:**
   - الكلاس `HarborZone : public IZone`.
   - `init()`: يحمّل الخامات (`wood.png`, `submarine_hull.png`, `metal.png`)، يسجّل **3 أضواء حصرية**:
     - `GL_LIGHT4` (Point): فانوس الرصيف الأصفر الدافئ.
     - `GL_LIGHT5` (Point): إضاءة حمراء داخل قمرة الغواصة تتحرك معها.
     - `GL_LIGHT6` (Spotlight): كشاف أمامي على أنف الغواصة (`cutoff = 30°`, `exponent = 12`) يتبع `submarineForward`.
   - `buildDock()`: رصيف خشبي `30×8` بألواح متناوبة، جوائز جانبية، أعمدة حتى قاع البحر، مرابط حبال، درابزين، صناديق شحن، فانوس عمود، وجسر صعود للغواصة. *(تم خفض AABB الرصيف لـ `y = 0.35f` لمنع التعليق عند المشي فوقه).*
   - `buildBoats()`: قارب خشبي يدوي (بدن، مقدمة مدببة، حواف حمراء، مقعدان، سارية وشراع ملفوف) يُرسم مرتين كقاربين راسيين جانبي الرصيف مع تمايل وطفو (`bobTime`).
   - `buildSubmarine()`: غواصة صفراء (هيكل `15×4`، مقدمة كروية، ذيل مخروطي، شريط أحمر، زعانف غوص، برج قيادة، بيريسكوب، **مروحة خلفية بـ 4 شفرات تدور باستمرار**، وعدسة كشاف مضيئة في المقدمة).
   - `buildCockpit()`: لوحة تحكم، 3 عدادات مضيئة، عمود بيريسكوب داخلي، مقعد قبطان، ومقود قيادة (`helmWheelAngle`) يدور أثناء التوجيه.
   - `updateSubmarineControls(float deltaTime)`: قيادة الغواصة داخل الميناء عند الجلوس (`W/S` سرعة، `A/D` التفاف، `Space/Shift` غوص وصعود).
   - `renderMirrors()`: مرآة رؤية خلفية داخل القمرة باتجاه `-submarineForward`.
   - `renderTransparent()`: قبة الرؤية الأمامية + 4 نوافذ جانبية زرقاء شفافة (`alpha = 0.40`).
   - `handleInput(const Camera&)`: `'E'` للدخول والخروج من الغواصة باستخدام `cameraPtr->attachToTarget(&submarinePosition, &submarineForward)` و `detach()` + صوت `door_open.wav` و `zone4_submarine.wav`.

3. **وين وكيف بتعدّل بقسمك:**
   - لتطوير الرصيف والمخازن/الرافعة: `buildDock()`.
   - لتطوير القوارب أو إضافة مركبة مائية **متحركة** ثالثة (مثل دراجة مائية أو قارب دورية يدور بمسار دائري): `buildBoats()` + `update()` + `renderOpaque()`.
   - لتطوير شكل الغواصة الخارجي/الداخلي: `buildSubmarine()`, `buildCockpit()`, `renderTransparent()`.
   - لتفعيل `.obj` صغيرة اختيارية: `[EXTERNAL MODEL SLOT: Z4_CRATE_PROP]` و `[EXTERNAL MODEL SLOT: Z4_HELM_PROP]`.

4. **مهامك المتبقية لتغطية متطلبات المشروع:**
   - [ ] تحويل أحد القاربين (أو إضافة قارب/زورق ثالث) إلى **مركبة مائية متحركة** بمسار دائري/ذهاب وإياب في الميناء حتى يكون هناك "عدة مركبات مائية متحركة" واضحة (ليس الغواصة فقط).
   - [ ] إصلاح التفصيل البصري للغواصة: حالياً قمرة القيادة داخل أسطوانة/كرة مغلقة (تظهر شفافة من الداخل بسبب `GL_CULL_FACE` لكن من الخارج لا يظهر داخل القمرة من الزجاج). يفضّل فتح مقدمة القمرة أو جعل جدارها الداخلي منفصلاً ومكشوفاً خلف قبة الزجاج.
   - [ ] إضافة كوليجن للغواصة نفسها عند تحركها (حالياً `submarineHullColliderId` ثابت عند موقع الرسو الأساسي حتى بعد تحريك الغواصة لمكان آخر!).
   - [ ] إضافة عناصر بحرية على الرصيف (رافعة تحميل صغيرة، براميل، عوامات نجاة، كشك مراقبة ميناء صغير).
   - [ ] إضافة `glMaterialfv` للمعادن الملمّعة في الغواصة والمروحة مقابل الخشب في الرصيف.
   - [ ] تجهيز الصور والأصوات الخاصة (`submarine_hull.png`, `zone4_submarine.wav`, أو `z4_*`) ولقطات شاشة للميناء ومنظور Driver's Seat للتقرير.

---

### Student 5 (Lead) — العالم، الصاروخ، النواة ودمج GitHub (`src/Core/`, `src/World/`, `src/main.cpp`)

1. **ملفاتك:**
   - `src/main.cpp`
   - `src/Core/*` (`MathTypes.h`, `Config.h`, `IZone.h`, `Logger.*`, `Camera.*`, `CollisionManager.*`, `TextureManager.*`, `LightingManager.*`, `AudioManager.*`, `PrimitiveDrawer.*`, `ObjModelLoader.*`)
   - `src/World/Terrain.h/.cpp`
   - `src/World/SineRocket.h/.cpp`
   - `src/World/WorldManager.h/.cpp`
   - `SpongeBob-s-City.vcxproj` وملفات الجذر (`README.md`, `.gitignore`, ...)

2. **شرح الكود الموجود حالياً عندك:**
   - `main.cpp`: تهيئة GLUT (`GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL`)، فحص Stencil (8 بت)، `glutIgnoreKeyRepeat(1)`، وربط كل الـ Callbacks.
   - `Camera`: 3 أوضاع (`FreeRoam` مع انزلاق كوليجن، `Orbit`، `DriverSeat` بالبوينتر `attachToTarget(Vec3*, Vec3*)` وحماية عند ضغط `'3'` قبل دخول الغواصة).
   - `LightingManager`: `GL_LIGHT0` Directional + `GL_LIGHT1–5` Point + `GL_LIGHT6` Spotlight + ضباب `GL_EXP2`.
   - `AudioManager`: قناتا MCI مستقلتان (`bgm_loop` + `zone_loop`) + `PlaySoundA(SND_ASYNC)` للمؤثرات القصيرة.
   - `TextureManager`: تحميل عبر `stb_image.h` مع توليد 11 خامة إجرائية 64×64 تلقائياً إذا غاب الملف.
   - `PrimitiveDrawer`: 15 Display List مسبقة التجميع + حماية `GL_LIST_INDEX` + خوارزمية المرآة المستوية بـ Stencil Buffer و `GL_CLIP_PLANE0`.
   - `ObjModelLoader`: قارئ `.obj` خفيف يدعم المثلثات والمربعات والـ n-gons (للقطع الصغيرة فقط).
   - `Terrain`: شبكة رملية `200×200` (`[-100, 100]`) مفلطحة تحت المباني، 4 طرق حجرية متشعبة من الساحة الوسطى، وقبة تدرج مائي (`buildUnderwaterDome`).
   - `SineRocket`: منصة إطلاق مفصّلة + صاروخ بمسار جيبي **عمودي**: `x = x0 + A*sin(w*t)`, `y = y0 + vy*t`, `z = z0`، مع تدوير الأنف على المماس وشعلة متحركة وإعادة تعيين عند `maxHeight = 75`.
   - `WorldManager`: خط رندرة بـ 4 مراحل صارمة (`Opaque` ← `SineRocket` ← `Mirrors` ← `Transparent` مرتّب من الأبعد للأقرب حسب مراكز المناطق).

3. **وين وكيف بتعدّل بقسمك:**
   - للتضاريس والخنادق والطرق وقبة الماء: `Terrain.cpp` (`generateHeightMap`, `buildConnectingPaths`, `buildUnderwaterDome`).
   - للصاروخ والمنصة: `SineRocket.cpp` و `Config.h`.
   - لترتيب الرندرة والتحكم العام: `WorldManager.cpp` و `main.cpp`.
   - للإضاءة/الخامات/الصوت: `LightingManager`, `TextureManager`, `AudioManager`.

4. **مهامك المتبقية لتغطية متطلبات المشروع:**
   - [ ] إضافة **خنادق عميقة وتضاريس صخرية واضحة (Deep Trenches)** على أطراف الخريطة وخارج المسارات في `Terrain::generateHeightMap()` لتحقيق شرط "رمال، صخور، خنادق عميقة".
   - [ ] تحسين `WorldManager::renderTransparentPass()` ليكون جاهزاً لعناصر شفافة أدق أو إضافة فقاعات ماء متصاعدة عامة في الساحة الوسطى لإحساس غمر أعمق تحت الماء.
   - [ ] تفعيل دالة helper للمواد (`glMaterialfv`) في `LightingManager` أو `PrimitiveDrawer` لتوفير خامات لامعة/مطفية حقيقية (`specular`/`shininess`).
   - [ ] توحيد إعدادات `SpongeBob-s-City.vcxproj` (منصة `Win32` حالياً `stdcpp20` بينما `x64` هي `stdcpp17` — يفضّل توحيدهم مع `opengl32.lib;glu32.lib;winmm.lib` الصريحة).
   - [ ] إنشاء **`.gitignore`** وتنظيف مجلدات البناء القديمة (`Debug/`, `x64/`, والمجلد المتداخل `SpongeBob-s-City/`) قبل رفع المشروع لـ GitHub.
   - [ ] إنشاء مجلد **`assets/`** (الصور المشتركة + `ambient_underwater.mp3` + `rocket_launch.wav` + `door_open.wav`) وكتابة **`README.md`** شامل لـ GitHub.
   - [ ] قيادة دمج برانشات الطلاب 1–4، بناء النسخة النهائية `x86`، وتجميع **التقرير PDF + فيديو الديمو (≤5 دقائق) + 10+ لقطات شاشة**.

---

## القسم 3: دليل Git و GitHub خطوة بخطوة (للطلاب + لقائدة الفريق)

### 1) أول مرة بعد تنزيل المشروع (Setup)
```bash
git clone <REPO_URL>
cd SpongeBob-s-City
```
بعدها على **Visual Studio 2026**:
1. افتح الملف `SpongeBob-s-City.slnx`.
2. من أعلى الواجهة غيّر المنصة إلى **`x86`** (`Debug | x86` أو `Release | x86`).
3. كليك يمين على الـ Solution في Solution Explorer ← اضغط **Restore NuGet Packages**.
4. اضغط **`Ctrl + Shift + B`** للبناء (Build)، وبعدين **`Ctrl + F5`** للتشغيل.

---

### 2) كيف كل طالب يعمل برانش خاص فيه ويرفع تعديلاته بأمان

> غيّر `X` و اسم البرانش حسب جدول القسم 1 (مثلاً Student 1: `feature/student1-houses` ومسار `src/Zones/Zone1_Houses`).

**أول مرة فقط (لإنشاء البرانش):**
```bash
git checkout main
git pull origin main
git checkout -b feature/studentX-zone-name
```

**بالمرات الجاية (للرجوع لبرانشك أو تحديثه من `main`):**
```bash
git checkout feature/studentX-zone-name
git pull origin main
```

**بعد ما تخلّص تعديلاتك وتجربها بـ Visual Studio (`x86`):**
```bash
git status
```
⚠️ **تأكد من ناتج `git status` إنو الملفات المعدّلة هي ملفات منطقتك فقط!**

**لا تستخدم `git add .` أبداً** (حتى ما ترفع `.vs/` أو `Debug/` أو `*.vcxproj` بالغلط). أضف مجلدك فقط:
```bash
git add src/Zones/Zone1_Houses
```
*(استبدل المسار بمجلدك: `Zone2_KrustyKrab` أو `Zone3_JellyfishPark` أو `Zone4_Harbor`)*

```bash
git commit -m "Zone X: concise description of your changes"
git push -u origin feature/studentX-zone-name
```

*(في حال أضفت صور/أصوات خاصة ببادئتك مثل `assets/textures/z1_*.png` أضفها بالاسم الصريح: `git add assets/textures/z1_example.png`)*

---

### 3) دليل قائدة الفريق — Student 5 (كيف تدمجي برانشات الـ 4 طلاب بأمان على `main`)

**الطريقة الموصى بها (عبر Pull Requests على GitHub — أو بالأوامر محلياً):**

```bash
# 1) التأكد إنك على main ومحدّثة
git checkout main
git pull origin main
git fetch origin

# 2) دمج كل طالب على حدة وفحص البناء بعد كل دمج (أو بعد كل الطلاب):
git merge --no-ff origin/feature/student1-houses -m "Merge Student 1 (Zone1_Houses)"
git merge --no-ff origin/feature/student2-krusty-krab -m "Merge Student 2 (Zone2_KrustyKrab)"
git merge --no-ff origin/feature/student3-jellyfish-park -m "Merge Student 3 (Zone3_JellyfishPark)"
git merge --no-ff origin/feature/student4-harbor -m "Merge Student 4 (Zone4_Harbor)"

# 3) اختبار البناء x86 والتشغيل في Visual Studio (Ctrl+Shift+B ثم Ctrl+F5)
#    تأكد من: صفر أخطاء، صفر glGetError()، كل المناطق الـ 4 تشتغل مع الصاروخ والغواصة

# 4) رفع النسخة المدمجة على GitHub
git push origin main
```

**إذا ظهر تعارض (نادر جداً طالما كل طالب التزم بمجلده):**
1. شغّل `git status` لتعرف أي ملف فيه تعارض.
2. لا تقبلي تعديلات `*.vcxproj` أو `.vs/` من برانش طالب (استعيدي نسخة `main`: `git checkout --ours SpongeBob-s-City.vcxproj`).
3. بعد الحل: `git add <file>` ثم `git commit` ثم أعيدي اختبار البناء `x86`.

---

## القسم 4: جرد كامل لمتطلبات المشروع (شو المعمول هلا vs شو ضالل علينا)

| المتطلب الرسمي (جامعة دمشق 2026–2027) | الحالة الحالية | شو موجود حالياً بالكود | شو ضالل علينا | المسؤول |
|---|---|---|---|---|
| **البيئة والتضاريس (رمل، صخور، خنادق عميقة، ضباب وتدرج مائي)** | 🟡 جزئي | شبكة `200×200` رملية مفلطحة تحت المناطق + 4 طرق متشعبة + قبة تدرج مائي + ضباب `GL_EXP2` | إضافة خنادق عميقة واضحة وتضاريس صخرية على الأطراف + إضافة صورة `sand.png` حقيقية بدل الإجرائية | Student 5 |
| **Zone 1: البيوت الخيالية (خارجي + داخلي)** | 🟡 جزئي | بيت الأناناس (خارجي كامل + غرفتين داخليتين + نوافذ مفرّغة + مرآة + باب/مصباح/ستائر تفاعلية) + صخرة باتريك ورأس شفيق خارجياً | داخلية بسيطة لصخرة باتريك و/أو بيت شفيق + تفاصيل خارجية إضافية + خامات وصوت حقيقي | Student 1 |
| **Zone 2: المطعم والساحة (خارجي + داخلي)** | 🟡 جزئي | مطعم Krusty Krab كامل خارجياً وداخلياً (صالة طعام + طاولات + كاشير قارب + مطبخ خلف `(50,0,42)` + مرآة + نوافذ مفرّغة + أبواب تفاعلية) | توسيع الساحة الخارجية (مقاعد/مظلات/زينة) + بخار/تفاصيل إضافية بالمطبخ + خامات وصوت حقيقي | Student 2 |
| **Zone 3: الحديقة والشعاب المرجانية (خارجي + داخلي)** | 🟡 جزئي | شعاب مرجانية، صخور، عشب متمايل، دولاب ملاهي دوّار، 14 قنديل متراقص، غرفة مراقبة بنافذة مفرّغة ومرآة وباب تفاعلي، وطنان تلقائي بالقرب | لعبة مائية ثانية + أسماك وفقاعات + ترتيب القناديل الشفافة back-to-front + خامات وصوت حقيقي | Student 3 |
| **Zone 4: الميناء البحري (رصيف + مركبات مائية + داخلية)** | 🟡 جزئي | رصيف `30×8` (بدون تعليق كوليجن) + قاربان راسيان متمايلان + غواصة قابلة للقيادة مع مروحة دوّارة وقمرة داخلية ومرآة و`GL_LIGHT6` كشاف | جعل قارب/مركبة ثانية **متحركة** + تحديث كوليجن الغواصة مع حركتها + تحسين كشف داخل القمرة من الخارج + خامات وصوت حقيقي | Student 4 |
| **منصة إطلاق الصاروخ بمسار Sine Wave عمودي** | ✅ مكتمل *(كود)* | منصة مفصّلة + صاروخ بمسار `x = x0 + A*sin(w*t), y = y0 + vy*t` يميل مع المماس، لهب متحرك، إعادة تعيين تلقائية، مفتاح `'R'` | إضافة ملفات `rocket.png` و `rocket_launch.wav` الحقيقية | Student 5 |
| **الشفافية والمرايا (Alpha Blending + Stencil)** | 🟡 جزئي | `GLUT_STENCIL` (8 بت)، `drawPlanarMirror()` في كل المناطق الـ 4، `GL_BLEND` مع `glDepthMask(GL_FALSE)` وفرز المناطق | عكس الكائنات المتحركة داخل المرايا (حالياً تعكس الـ Display List الثابت فقط) + فرز فردي للقناديل | الطلاب 1–5 |
| **أنماط الكاميرا الـ 3 (`Free Roam`, `Orbit`, `Driver's Seat`)** | ✅ مكتمل | كلها شغالة بالمفاتيح `'1'`, `'2'`, `'3'` مع `attachToTarget(&pos, &fwd)` وحماية عند ضغط `'3'` قبل دخول الغواصة | اختيارياً: إظهار رسالة HUD خفيفة على الشاشة عند تبديل الوضع | Student 5 |
| **الحركة والرسوم المتحركة (Animation)** | ✅ مكتمل | أبواب دوّارة، ستائر، 14 قنديل ومجسات، أعشاب متمايلة، دولاب ملاهي، قوارب تتمايل، غواصة ومروحة ومقود، صاروخ جيبي | إضافة حركة لقارب إضافي وأسماك وفقاعات | الطلاب 1–4 |
| **الإضاءة والمواد (Lighting & Materials)** | 🟡 جزئي | كل أنواع الإضاءة مطبقة فعلاً: Directional (`GL_LIGHT0`), Point (`GL_LIGHT1–5`), Spotlight (`GL_LIGHT6`) بدون تضارب | لا توجد `glMaterialfv` مخصصة لكل سطح (الكل يعتمد على `GL_COLOR_MATERIAL` فقط) | الطلاب 1–5 |
| **الإكساء (Texturing)** | 🟡 جزئي | `stb_image.h` + 11 خامة إجرائية 64×64 تعمل تلقائياً وبشكل نظيف | **مجلد `assets/textures/` غير موجود على القرص بعد** — يجب إضافة الصور الـ 12 الحقيقية | الطلاب 1–5 |
| **التصادم والفيزياء البسيطة (Collision)** | ✅ مكتمل | `CollisionManager` بـ AABBs + انزلاق على الجدران + تعطيل/تفعيل ديناميكي للأبواب والغواصة + معاينة wireframes بـ `'B'` | تحديث كوليجن الغواصة بعد تحريكها + مراجعة كوليجن قاع البحر مع الحفر الجديدة | Student 4 & 5 |
| **التفاعلات (`'E'` key)** | ✅ مكتمل | أبواب المناطق 1–3، مصباح النوم (`GL_LIGHT1`)، ستائر الصالون، دخول/خروج الغواصة، وإطلاق الصاروخ (`'R'`) | تحسين أولوية `handleInput` في Zone 1 لو كان اللاعب قريب من عنصرين معاً | Student 1 |
| **البرمجة كائنية التوجه وعزل المناطق (OOP & Isolation)** | ✅ مكتمل | واجهة `IZone`، Singletons لكل المديرين، صفر `#include` متقاطع بين المناطق | *(ملاحظة: لا يوجد كلاس `GameObject` مشترك — التنظيم الحالي مبني على `IZone` + مديرين)* | Student 5 |
| **بونص 1: Display Lists** | ✅ مكتمل | **33 Display List** (15 في `PrimitiveDrawer` + 3 `Terrain` + 2 `SineRocket` + 3 `Zone1` + 3 `Zone2` + 3 `Zone3` + 4 `Zone4`) مع حماية `GL_LIST_INDEX` | لا يوجد نقص | الكل |
| **بونص 2: الصوت الديناميكي المتغيّر بالموقع** | 🟡 جزئي | قناتا MCI مستقلتان (`bgm_loop` + `zone_loop`) + `PlaySoundA` للـ SFX، وتغيير تلقائي لطنان القناديل بالقرب | **مجلد `assets/audio/` غير موجود على القرص بعد** — يجب إضافة ملفات الصوت الـ 7 | الطلاب 1–5 |
| **ملف `README.md` ومستودع GitHub منظّم** | ❌ ناقص | لا يوجد `.git` أو `.gitignore` أو `README.md` بعد | تهيئة Git + `.gitignore` + تنظيف مجلدات البناء القديمة + كتابة `README.md` | Student 5 |
| **التقرير PDF (شرح المشروع وتوزيع العمل)** | ❌ ناقص | غير موجود بعد | كتابة وتصدير تقرير PDF يوضح المعمارية، الخوارزميات، وتوزيع عمل الـ 5 طلاب | الكل |
| **فيديو الديمو (≤ 5 دقائق)** | ❌ ناقص | غير موجود بعد | تسجيل فيديو يستعرض كل المناطق، الكاميرات الـ 3، المرايا، الشفافية، الصاروخ، والغواصة | Student 5 |
| **لقطات الشاشة (≥ 10 صور)** | ❌ ناقص | غير موجود بعد | التقاط 10+ صور واضحة للمشاهد الرئيسية والداخليات والمرايا والكوليجن (`'B'`) | الكل |

---

## القسم 5: تنبيهات نهائية قبل التسليم والمناقشة

1. **قاعدة النمذجة اليدوية الصارمة (مهمة جداً في علامة المناقشة):**
   - كل المباني والغرف والداخليات والرصيف والغواصة والأرصفة والصخور والصاروخ في هذا المشروع **مبنية يدوياً 100% بكود OpenGL 2.1**.
   - إذا أردتم استخدام أي ملف `.obj` خارجي عبر `ObjModelLoader` (الـ 8 خانات المعلّقة حالياً في `MISSING_ASSETS_GUIDE.md`)، يجب أن يكون **فقط لقطعة زخرفية صغيرة** (كرسي، مصباح، برغر، سمكة، صندوق، مقود)، وممنوع منعاً باتاً استخدام موديل جاهز لمبنى كامل أو غرفة أو غواصة.
2. **جاهزية المناقشة الشفهية (كل طالب لازم يفهم قسمه):**
   - تأكدوا إن كل طالب حافظ اسم ملفاته، خانة الإضاءة تبعه، وكيف بيشتغل فتح الباب / المرايا (`GL_STENCIL`) / الشفافية (`GL_BLEND` + `glDepthMask(GL_FALSE)`) / الـ Display Lists داخل قسمه.
3. **قائمة متطلبات التسليم النهائي على GitHub:**
   - [ ] كامل الكود المصدري (`src/`) والمكتبات (`Libs/`, `packages/`) بدون مجلدات البناء المؤقتة (`Debug/`, `x64/`, `.vs/`).
   - [ ] كل ملفات الإكساء والصوت داخل `assets/textures/` و `assets/audio/` (والتأكد من تشغيلها بجانب الـ `.exe`).
   - [ ] ملف `README.md` مرتّب يشرح التشغيل والمفاتيح وأسماء الطلاب الـ 5 وتوزيع المهام.
   - [ ] تقرير **PDF** كامل (فكرة المشروع، التقنيات، الخوارزميات، وتوزيع العمل على الـ 5 طلاب).
   - [ ] فيديو **Demo** مدته **أقل من 5 دقائق** يظهر كل الميزات والتفاعلات.
   - [ ] **10 لقطات شاشة على الأقل** من زوايا مختلفة (لقطة شاملة + المناطق الـ 4 من الداخل والخارج + المرايا + إطلاق الصاروخ + قيادة الغواصة).
