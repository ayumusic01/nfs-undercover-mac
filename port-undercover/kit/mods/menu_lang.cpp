// menu_lang.cpp - the settings menu in the game's language (2026-11-17; Chinese added 2026-12-26).
//
// The menu is written in English. When the game itself is Russian or Chinese (the profile registry's
// "Language" says "Russian" or "Chinese"), every string the menu shows - page names, section names, row
// names, values, the help under the list, timing notes, statuses and the key prompts - goes through
// mods_menu_tr: an exact English -> Russian / English -> Chinese table. The kit's own strings are below;
// a mod adds its own from its manifest (label_ru/help_ru/choices_ru or label_zh/help_zh/choices_zh beside
// label, help and choices). Strings with numbers in them ("40 FPS", "3 changes not applied yet ...") are
// matched by pattern. A string with no translation stays English. Every other language keeps the English menu.
// RECOMP_MENU_LANG=ru, zh or en overrides the game's language (tests, A/B).
#include "menu_lang.h"
#include "../platform/os.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <regex>
#include <string>

extern "C" __attribute__((weak)) int recomp_registry_find_string(const char *, char *, int) {
    return 0;
}

namespace {
std::mutex g_mu;
std::map<std::string, std::string> &table(int lang) {
    static std::map<std::string, std::string> t[3];
    return t[lang == 2 ? 2 : 1];
}
int g_lang = -1; // -1 not decided yet, 0 English, 1 Russian, 2 Chinese

const char *const kRussian[][2] = {
    // Pages and sections.
    {"Graphics", "Графика"},
    {"Mods", "Моды"},
    {"Controls", "Управление"},
    {"Display", "Экран"},
    {"Image quality", "Качество изображения"},
    {"Appearance", "Внешний вид"},
    {"Defaults", "Значения по умолчанию"},
    {"Mod actions", "Действия модов"},
    {"Saves", "Сохранения"},
    {"Nothing waits for Apply: the changes here took effect when you made them.",
     "Применять нечего: изменения здесь уже вступили в силу, когда вы их сделали."},
    {"restart", "перезапуск"},
    {"Extra Options", "Extra Options"},
    {"Save files", "Файлы сохранения"},
    {"Load a save to see its settings", "Загрузите сохранение, чтобы открыть его настройки"},
    {"save", "сохранение"},
    {"shared", "общая"},
    {"this save's own setting", "своя у этого сохранения"},
    {"shared by all saves", "общая для всех сохранений"},
    {"No save files", "Нет файлов сохранения"},
    {"Moves this save to the Trash (Finder can put it back). Delete a save that isn't loaded: if you are playing "
     "it, the game writes it again - choose another save or a new game first.",
     "Перемещает это сохранение в Корзину (из Finder его можно вернуть). Удаляйте сохранение, которое сейчас не "
     "загружено: если вы в нём играете, игра запишет его снова - сначала выберите другое сохранение или новую игру."},
    {"Visual restorations and enhancements", "Восстановление и улучшение графики"},
    {"Controller feedback", "Отдача контроллера"},
    {"Career and customization", "Карьера и тюнинг"},
    {"Unlocks", "Открытие контента"},
    {"Races and pursuits", "Гонки и погони"},
    {"Driving", "Вождение"},
    {"World and weather", "Мир и погода"},
    {"Cheats", "Читы"},
    {"Audio", "Звук"},
    {"Verified fixes and compatibility", "Проверенные исправления и совместимость"},
    {"Other", "Другое"},
    {"Diagnostics", "Диагностика"},
    {"On-screen controls", "Экранное управление"},
    {"Controller", "Джойстик"},
    // 2026-11-24 redesign: categories, subcategories, the marks under a row, the page buttons, short hints.
    {"Screen", "Экран"},
    {"Window and frame rate", "Окно и частота кадров"},
    {"Resolution and sharpness", "Разрешение и чёткость"},
    {"Screen layout", "Размещение на экране"},
    {"Image", "Изображение"},
    {"Detail and distance", "Детализация и дальность"},
    {"Light and colour", "Свет и цвет"},
    {"Camera effects", "Эффекты камеры"},
    {"HDR", "HDR"},
    {"Game mods", "Моды игры"},
    {"Races and police", "Гонки и полиция"},
    {"Cars", "Машины"},
    {"Game and money", "Игра и деньги"},
    {"Police and heat", "Полиция и розыск"},
    {"Driving, camera and keys", "Езда, камера и клавиши"},
    {"Game", "Игра"},
    {"Start-up and menus", "Запуск и меню"},
    {"Buttons and vibration", "Кнопки и вибрация"},
    {"Trackpad", "Тачпад"},
    {"Vibration", "Вибрация"},
    {"Applies immediately", "Действует немедленно"},
    {"Applies on Save", "После «Сохранить»"},
    {"From the next load", "Со следующей загрузки"},
    {"From the next race", "Со следующего заезда"},
    {"Needs a restart", "Требует перезапуска"},
    {"After the game's video setting", "После видеонастройки игры"},
    {"Saved", "Сохранено"},
    {"Waiting for restart", "Ожидание перезапуска"},
    {"Not saved", "Не сохранено"},
    {"Shared", "Общая"},
    {"Save file", "Сохранение"},
    {"Save", "Сохранить"},
    {"Saving...", "Сохраняю..."},
    {"Nothing to save: every change here was saved when you made it.",
     "Сохранять нечего: изменения здесь сохраняются сразу."},
    {"Defaults marked: Save uses them, Discard forgets them.",
     "Значения по умолчанию отмечены: «Сохранить» — применить, «Отменить» — забыть."},
    {"\xe2\x86\x91\xe2\x86\x93 choose   \xe2\x86\x90\xe2\x86\x92 change   Tab page   Esc close",
     "\xe2\x86\x91\xe2\x86\x93 выбор   \xe2\x86\x90\xe2\x86\x92 изменить   Tab страница   Esc закрыть"},
    {"Saves the changes marked \"Not saved\".\nEverything else is saved the moment you change it.",
     "Сохраняет изменения с пометкой «Не сохранено».\nВсё остальное сохраняется сразу, как только вы его меняете."},
    {"Forgets the changes marked \"Not saved\".", "Забывает изменения с пометкой «Не сохранено»."},
    {"Marks every setting of this page at its default value.\nSave uses them, Discard forgets them.",
     "Отмечает для всех пунктов этой страницы значения по умолчанию.\n«Сохранить» применяет их, «Отменить» — забывает."},
    {"Closes the menu (Esc or F10 too).\nChanges not saved yet are forgotten.",
     "Закрывает меню (также Esc или F10).\nНесохранённые изменения забываются."},
    {"How the game is shown:\nWindowed - in a window.\nBorderless - the whole screen, quick to switch to other apps.\n"
     "Full screen - the real full-screen mode.",
     "Как показывать игру:\nВ окне — в обычном окне.\nБез рамки — на весь экран, быстро переключается на другие "
     "программы.\nПолноэкранный — настоящий полноэкранный режим."},
    {"The most frames a second the game draws.\nScreen - your display's rate (120 on a MacBook Pro, 60 on other Macs).\n"
     "40 and 60 - less heat and power.\nMaximum - as many as it can (up to 960).\nOriginal - the game sets the pace.",
     "Сколько кадров в секунду игра рисует самое большее.\nЭкран — частота дисплея (120 на MacBook Pro, 60 на других "
     "Mac).\n40 и 60 — меньше нагрев и расход батареи.\nМаксимум — сколько успеет (до 960).\nКак в игре — темп задаёт "
     "сама игра."},
    {"Frame counters or a frame-time graph in a corner.\nF11 switches it too.",
     "Счётчики кадров или график времени кадра в углу.\nКлавиша F11 тоже переключает."},
    {"On - frames come evenly, one per screen refresh, none thrown away.\nOff - a little less delay, less even.\n"
     "No effect with the frame limit \"original\".",
     "Вкл. — кадры идут ровно, по одному на обновление экрана, без потерь.\nВыкл. — задержка чуть меньше, но менее "
     "плавно.\nПри ограничении «как в игре» не действует."},
    {"Sharper road, wall and ground textures seen at an angle.\nGame's own - as the game asks.\n"
     "Trilinear - without anisotropic filtering.\n4x-16x - the higher, the sharper.\nText, the HUD and movies are not "
     "affected.",
     "Чёткость дороги, стен и земли под углом.\nКак в игре — как просит игра.\nТрилинейная — без анизотропной "
     "фильтрации.\n4x–16x — чем больше, тем чётче.\nТекст, интерфейс и ролики не меняются."},
    {"Moves this save to the Trash (Finder can put it back).\nDon't delete the save you are playing: the game writes it "
     "again.",
     "Перемещает сохранение в Корзину (из Finder его можно вернуть).\nНе удаляйте сохранение, в котором играете: игра "
     "запишет его снова."},
    // Display rows and values.
    {"Display", "Экран"},
    {"windowed", "в окне"},
    {"borderless", "во весь экран без рамки"},
    {"fullscreen", "полноэкранный"},
    {"Frame limit", "Ограничение кадров"},
    {"original", "как в игре"},
    {"Performance overlay", "Счётчик производительности"},
    {"off", "выкл."},
    {"counters", "счётчики"},
    {"graph", "график"},
    {"World filtering", "Фильтрация текстур мира"},
    {"Game's own", "Как в игре"},
    {"Trilinear", "Трилинейная"},
    {"4x anisotropic", "Анизотропная 4x"},
    {"8x anisotropic", "Анизотропная 8x"},
    {"16x anisotropic", "Анизотропная 16x"},
    {"Vertical sync", "Вертикальная синхронизация"},
    {"On", "Вкл."},
    {"Off", "Выкл."},
    {"Resolution", "Разрешение"},
    {"Textures", "Текстуры"},
    {"HD pack", "HD-пакет"},
    {"UI scale", "Масштаб интерфейса"},
    {"auto", "авто"},
    // The Controls page's controller picture (2026-11-22).
    {"Controller connected: ", "Подключён джойстик: "},
    {"No controller connected", "Джойстик не подключён"},
    {"Select in menus", "Выбор в меню"},
    {"Back", "Назад"},
    {"Gas", "Газ"},
    {"Pause", "Пауза"},
    {"Steering", "Руль"},
    {"Menu items", "Пункты меню"},
    {"Set in the game", "Назначается в игре"},
    {"Other buttons: the game's Pause > Settings > Controls.", "Остальные кнопки: в игре Пауза > Настройки > Управление."},
    {"Brake, reverse", "Тормоз, задний ход"},
    {"Select in menus, nitro", "Выбор в меню, нитро"},
    {"Back, speedbreaker", "Назад, замедление"},
    {"Handbrake", "Ручник"},
    {"Look back", "Взгляд назад"},
    {"Helicopter: stick flies, right trigger up, left down.", "Вертолёт: стик - полёт, правый курок - вверх, левый - вниз."},
    // Actions.
    {"Apply", "Применить"},
    {"Discard", "Отменить"},
    {"Restore appearance defaults", "Вернуть внешний вид по умолчанию"},
    {"Restore this section's defaults", "Вернуть значения раздела по умолчанию"},
    {"Restore graphics defaults", "Вернуть графику по умолчанию"},
    {"Close", "Закрыть"},
    {"Tab or click to change page", "Tab или щелчок - другая страница"},
    {"Tab, or click a page name", "Tab или щелчок по названию страницы"},
    {"Display mode", "Режим экрана"},
    // Timing.
    {"Applies now", "Действует сразу"},
    {"Applies when you choose Apply", "Действует после «Применить»"},
    {"Applies at the next screen or load", "Действует со следующего экрана или загрузки"},
    {"Applies to the next eligible event", "Действует со следующего подходящего заезда"},
    {"New careers only", "Только для новой карьеры"},
    {"Applies after restarting the game", "Действует после перезапуска игры"},
    {"Applies when a detail level is chosen in the game's Video menu",
     "Действует после выбора уровня детализации в видеонастройках игры"},
    // Statuses.
    {"Applying...", "Применяю..."},
    {"Already at the defaults.", "Уже стоят значения по умолчанию."},
    {"Discarded the changes.", "Изменения отменены."},
    {"Type the number, then press Return or Apply.", "Наберите число, затем нажмите Enter или «Применить»."},
    // Help.
    {"Window, borderless full screen or full screen.",
     "Как показывать игру: в окне, во весь экран без рамки (быстро переключается на другие программы) или в "
     "настоящем полноэкранном режиме."},
    {"The most frames a second the game draws. \"Screen\" is your display's refresh rate (120 on a MacBook Pro with "
     "ProMotion, 60 on other Macs). 40 and 60 save power and heat. \"Maximum\" draws as many as it can (up to 960); "
     "the screen still shows at most its refresh rate. \"Original\" leaves the pacing to the game.",
     "Сколько кадров в секунду игра рисует самое большее. «Экран» - частота вашего дисплея (120 на MacBook Pro с "
     "ProMotion, 60 на остальных Mac). 40 и 60 экономят батарею и меньше греют Mac. «Максимум» - сколько игра "
     "успеет (до 960), но экран всё равно покажет не больше своей частоты. «Как в игре» - темп задаёт сама игра."},
    {"On: each new frame waits for the screen to be ready for it, so frames arrive evenly, one per refresh (or every "
     "second or third refresh with a lower frame limit), with no frames thrown away. Off: the game draws as fast as "
     "the frame limit lets it and the screen shows the newest frame at each refresh; a little less delay, less even. "
     "Has no effect with the frame limit \"original\".",
     "Вкл.: каждый новый кадр ждёт, пока экран будет готов его показать, поэтому кадры идут ровно, по одному на "
     "обновление экрана (или раз в два-три обновления при меньшем ограничении), и ни один не пропадает зря. Выкл.: "
     "игра рисует так быстро, как позволяет ограничение кадров, а экран показывает самый свежий кадр; задержка "
     "чуть меньше, но плавность хуже. При ограничении «как в игре» не действует."},
    {"Frame counters or a frame-time graph in a corner (F11 cycles it too).",
     "Счётчики кадров или график времени кадра в углу экрана. Клавиша F11 переключает его тоже."},
    {"Sharper road, wall and terrain textures at an angle. \"Game's own\" keeps the filtering the game asks for; 4x-16x "
     "apply that anisotropy to every world texture, Trilinear turns it off. Text, the HUD, movies, shadows and "
     "lighting are not affected.",
     "Чёткость дороги, стен и земли под углом. «Как в игре» оставляет фильтрацию, которую просит игра; 4x-16x "
     "включают такую анизотропную фильтрацию для всех текстур мира, «Трилинейная» её выключает. Текст, интерфейс, "
     "ролики, тени и освещение не меняются."},
    {"Commit the changes marked with a dot.", "Применить изменения, отмеченные точкой."},
    {"Forget the changes not yet applied.", "Отменить ещё не применённые изменения."},
    {"Marks the Appearance section's default values (the Definitive look) as changes; Apply commits them. Quality, "
     "anti-aliasing, filtering, resolution and the frame limit stay as they are.",
     "Отмечает значения раздела «Внешний вид» по умолчанию как изменения; «Применить» их включает. Качество, "
     "сглаживание, фильтрация, разрешение и ограничение кадров не меняются."},
    {"Marks the default values of World filtering, Quality, anti-aliasing and the Appearance section as changes; "
     "Apply commits them. The window mode, resolution and frame limit stay as they are.",
     "Отмечает значения по умолчанию для фильтрации, качества, сглаживания и раздела «Внешний вид» как изменения; "
     "«Применить» их включает. Режим окна, разрешение и ограничение кадров не меняются."},
    {"Keys: Up/Down choose    Left/Right change    Enter select    Tab next page    Esc or F10 close\n"
     "Mouse: point at a row, click it or its < > arrows, click a page name, wheel scrolls    Pad: L1/R1 pages",
     "Клавиши: вверх/вниз - выбор, влево/вправо - изменить, Tab - страница, Esc или F10 - закрыть\n"
     "Мышь: наведите на строку - подсказка внизу, щелчок или < > - изменить, колёсико - прокрутка"},
    // Controls rows.
    {"Controls", "Управление"},
    {"Edit controls", "Настроить управление"},
    {"Controls size", "Размер кнопок"},
    {"Controls opacity", "Прозрачность кнопок"},
    {"Button haptics", "Отклик кнопок"},
    {"Editor snapping", "Привязка в редакторе"},
    {"Pad with controller", "Кнопки при подключённом контроллере"},
    {"Small", "Маленький"},
    {"Medium", "Средний"},
    {"Large", "Большой"},
    {"hidden", "скрыты"},
    {"on", "вкл."},
};

// The Chinese menu. Keys are the exact English strings of the kit and its manifests; the game's own
// Simplified/Traditional Chinese release both select this table.
const char *const kChinese[][2] = {
    // Pages and sections.
    {"Graphics", "图形"},
    {"Mods", "模组"},
    {"Controls", "控制"},
    {"Display", "显示"},
    {"Image quality", "画质"},
    {"Appearance", "外观"},
    {"Defaults", "默认值"},
    {"Mod actions", "模组操作"},
    {"Saves", "存档"},
    {"Nothing waits for Apply: the changes here took effect when you made them.",
     "无需应用：此处的更改在修改时已经生效。"},
    {"restart", "需重启"},
    {"Extra Options", "额外选项"},
    {"Save files", "存档文件"},
    {"Load a save to see its settings", "加载存档后可查看其设置"},
    {"save", "存档"},
    {"shared", "共用"},
    {"this save's own setting", "此存档专属"},
    {"shared by all saves", "所有存档共用"},
    {"No save files", "没有存档文件"},
    {"Moves this save to the Trash (Finder can put it back). Delete a save that isn't loaded: if you are playing "
     "it, the game writes it again - choose another save or a new game first.",
     "将此存档移到废纸篓（可在访达中放回）。请删除未加载的存档：若正在游玩，游戏会重新写入——请先选择其他存档或开始新游戏。"},
    {"Visual restorations and enhancements", "视觉修复与增强"},
    {"Controller feedback", "手柄反馈"},
    {"Career and customization", "生涯与改装"},
    {"Unlocks", "解锁内容"},
    {"Races and pursuits", "比赛与追捕"},
    {"Driving", "驾驶"},
    {"World and weather", "世界与天气"},
    {"Cheats", "作弊"},
    {"Audio", "音频"},
    {"Verified fixes and compatibility", "已验证的修复与兼容性"},
    {"Other", "其他"},
    {"Diagnostics", "诊断"},
    {"On-screen controls", "屏幕按键"},
    {"Controller", "手柄"},
    // Categories, subcategories, the marks under a row, the page buttons, short hints.
    {"Screen", "屏幕"},
    {"Window and frame rate", "窗口与帧率"},
    {"Resolution and sharpness", "分辨率与清晰度"},
    {"Screen layout", "屏幕布局"},
    {"Image", "图像"},
    {"Detail and distance", "细节与视距"},
    {"Light and colour", "光线与色彩"},
    {"Camera effects", "镜头效果"},
    {"HDR", "HDR"},
    {"Game mods", "游戏模组"},
    {"Races and police", "比赛与警车"},
    {"Cars", "车辆"},
    {"Game and money", "游戏与金钱"},
    {"Police and heat", "警察与通缉度"},
    {"Driving, camera and keys", "驾驶、镜头与按键"},
    {"Game", "游戏"},
    {"Start-up and menus", "启动与菜单"},
    {"Buttons and vibration", "按键与振动"},
    {"Trackpad", "触控板"},
    {"Vibration", "振动"},
    {"Applies immediately", "立即生效"},
    {"Applies on Save", "点击「保存」后生效"},
    {"From the next load", "下次读取时生效"},
    {"From the next race", "下场比赛生效"},
    {"Needs a restart", "需重启游戏"},
    {"After the game's video setting", "随游戏视频设置生效"},
    {"Saved", "已保存"},
    {"Waiting for restart", "等待重启"},
    {"Not saved", "未保存"},
    {"Shared", "共用"},
    {"Save file", "存档"},
    {"Save", "保存"},
    {"Saving...", "保存中..."},
    {"Nothing to save: every change here was saved when you made it.",
     "无需保存：此处的更改在修改时已经保存。"},
    {"Defaults marked: Save uses them, Discard forgets them.",
     "已标记默认值：「保存」应用，「放弃」忽略。"},
    {"\xe2\x86\x91\xe2\x86\x93 choose   \xe2\x86\x90\xe2\x86\x92 change   Tab page   Esc close",
     "\xe2\x86\x91\xe2\x86\x93 选择   \xe2\x86\x90\xe2\x86\x92 更改   Tab 切换页面   Esc 关闭"},
    {"Saves the changes marked \"Not saved\".\nEverything else is saved the moment you change it.",
     "保存标记为「未保存」的更改。\n其余更改在修改时立即保存。"},
    {"Forgets the changes marked \"Not saved\".", "放弃标记为「未保存」的更改。"},
    {"Marks every setting of this page at its default value.\nSave uses them, Discard forgets them.",
     "将本页所有设置标记为默认值。\n「保存」应用，「放弃」忽略。"},
    {"Closes the menu (Esc or F10 too).\nChanges not saved yet are forgotten.",
     "关闭菜单（Esc 或 F10 也可）。\n未保存的更改将被放弃。"},
    {"How the game is shown:\nWindowed - in a window.\nBorderless - the whole screen, quick to switch to other apps.\n"
     "Full screen - the real full-screen mode.",
     "游戏的显示方式：\n窗口 — 在窗口中运行。\n无边框 — 铺满整个屏幕，便于快速切换到其他应用。\n全屏 — 真正的全屏模式。"},
    {"The most frames a second the game draws.\nScreen - your display's rate (120 on a MacBook Pro, 60 on other Macs).\n"
     "40 and 60 - less heat and power.\nMaximum - as many as it can (up to 960).\nOriginal - the game sets the pace.",
     "游戏每秒最多绘制的帧数。\n屏幕 — 显示器刷新率（MacBook Pro 为 120，其他 Mac 为 60）。\n40 和 60 — 发热更低、更省电。"
     "\n最大 — 尽可能多（最高 960）。\n原始 — 由游戏自行控制节奏。"},
    {"Frame counters or a frame-time graph in a corner.\nF11 switches it too.",
     "在角落显示帧率计数器或帧时间曲线。\n按 F11 也可切换。"},
    {"On - frames come evenly, one per screen refresh, none thrown away.\nOff - a little less delay, less even.\n"
     "No effect with the frame limit \"original\".",
     "开 — 帧率均匀，每次屏幕刷新一帧，不丢帧。\n关 — 延迟略低，但不够平滑。\n帧率限制为「原始」时无效。"},
    {"Sharper road, wall and ground textures seen at an angle.\nGame's own - as the game asks.\n"
     "Trilinear - without anisotropic filtering.\n4x-16x - the higher, the sharper.\nText, the HUD and movies are not "
     "affected.",
     "斜视角下更清晰的路、墙和地面纹理。\n游戏原始 — 按游戏设置。\n三线性 — 不使用各向异性过滤。\n4x–16x — 数值越高越清晰。"
     "\n文字、界面和过场动画不受影响。"},
    {"Moves this save to the Trash (Finder can put it back).\nDon't delete the save you are playing: the game writes it "
     "again.",
     "将此存档移到废纸篓（可在访达中放回）。\n请勿删除正在游玩的存档：游戏会重新写入。"},
    // Display rows and values.
    {"Display", "显示"},
    {"windowed", "窗口"},
    {"borderless", "无边框全屏"},
    {"fullscreen", "全屏"},
    {"Frame limit", "帧率限制"},
    {"original", "原始"},
    {"Performance overlay", "性能显示"},
    {"off", "关"},
    {"counters", "计数器"},
    {"graph", "曲线"},
    {"World filtering", "场景纹理过滤"},
    {"Game's own", "游戏原始"},
    {"Trilinear", "三线性"},
    {"4x anisotropic", "各向异性 4x"},
    {"8x anisotropic", "各向异性 8x"},
    {"16x anisotropic", "各向异性 16x"},
    {"Vertical sync", "垂直同步"},
    {"On", "开"},
    {"Off", "关"},
    {"Resolution", "分辨率"},
    {"Textures", "纹理"},
    {"HD pack", "高清材质包"},
    {"UI scale", "界面缩放"},
    {"auto", "自动"},
    // The Controls page's controller picture.
    {"Controller connected: ", "已连接手柄："},
    {"No controller connected", "未连接手柄"},
    {"Select in menus", "菜单选择"},
    {"Back", "返回"},
    {"Gas", "油门"},
    {"Pause", "暂停"},
    {"Steering", "转向"},
    {"Menu items", "菜单项"},
    {"Set in the game", "在游戏中设置"},
    {"Other buttons: the game's Pause > Settings > Controls.", "其他按键：游戏内「暂停 > 设置 > 控制」。"},
    {"Brake, reverse", "刹车、倒车"},
    {"Select in menus, nitro", "菜单选择、氮气"},
    {"Back, speedbreaker", "返回、速破"},
    {"Handbrake", "手刹"},
    {"Look back", "回头看"},
    {"Helicopter: stick flies, right trigger up, left down.", "直升机：摇杆控制飞行，右扳机上升，左扳机下降。"},
    // Actions.
    {"Apply", "应用"},
    {"Discard", "放弃"},
    {"Restore appearance defaults", "恢复外观默认值"},
    {"Restore this section's defaults", "恢复本分区默认值"},
    {"Restore graphics defaults", "恢复图形默认值"},
    {"Close", "关闭"},
    {"Tab or click to change page", "Tab 或点击切换页面"},
    {"Tab, or click a page name", "Tab 或点击页面名称"},
    {"Display mode", "显示模式"},
    // Timing.
    {"Applies now", "立即生效"},
    {"Applies when you choose Apply", "选择「应用」后生效"},
    {"Applies at the next screen or load", "下次进入界面或读取时生效"},
    {"Applies to the next eligible event", "下次符合条件的赛事生效"},
    {"New careers only", "仅对新生涯生效"},
    {"Applies after restarting the game", "重启游戏后生效"},
    {"Applies when a detail level is chosen in the game's Video menu",
     "在游戏「视频」设置中选择细节等级后生效"},
    // Statuses.
    {"Applying...", "应用中..."},
    {"Already at the defaults.", "已是默认值。"},
    {"Discarded the changes.", "已放弃更改。"},
    {"Type the number, then press Return or Apply.", "输入数字后按回车或「应用」。"},
    // Help.
    {"Window, borderless full screen or full screen.", "以窗口、无边框全屏或全屏方式显示游戏。"},
    {"The most frames a second the game draws. \"Screen\" is your display's refresh rate (120 on a MacBook Pro with "
     "ProMotion, 60 on other Macs). 40 and 60 save power and heat. \"Maximum\" draws as many as it can (up to 960); "
     "the screen still shows at most its refresh rate. \"Original\" leaves the pacing to the game.",
     "游戏每秒最多绘制的帧数。「屏幕」为显示器刷新率（支持 ProMotion 的 MacBook Pro 为 120，其他 Mac 为 60）。"
     "40 和 60 更省电、发热更低。「最大」尽可能多绘制（最高 960），但屏幕最多仍按刷新率显示。「原始」由游戏自行控制节奏。"},
    {"On: each new frame waits for the screen to be ready for it, so frames arrive evenly, one per refresh (or every "
     "second or third refresh with a lower frame limit), with no frames thrown away. Off: the game draws as fast as "
     "the frame limit lets it and the screen shows the newest frame at each refresh; a little less delay, less even. "
     "Has no effect with the frame limit \"original\".",
     "开：每帧都等待屏幕就绪，因此帧率均匀，每次刷新显示一帧（帧率限制较低时每隔两三次刷新一帧），不会丢帧。"
     "关：游戏按帧率限制尽快绘制，屏幕每次刷新显示最新一帧；延迟略低，但流畅度稍差。帧率限制为「原始」时无效。"},
    {"Frame counters or a frame-time graph in a corner (F11 cycles it too).",
     "在屏幕角落显示帧率计数器或帧时间曲线（按 F11 也可切换）。"},
    {"Sharper road, wall and terrain textures at an angle. \"Game's own\" keeps the filtering the game asks for; 4x-16x "
     "apply that anisotropy to every world texture, Trilinear turns it off. Text, the HUD, movies, shadows and "
     "lighting are not affected.",
     "斜视角下更清晰的路、墙和地面纹理。「游戏原始」保留游戏本身的过滤方式；4x–16x 为所有场景纹理启用各向异性过滤，"
     "「三线性」将其关闭。文字、界面、过场动画、阴影和光照不受影响。"},
    {"Commit the changes marked with a dot.", "应用带圆点标记的更改。"},
    {"Forget the changes not yet applied.", "放弃尚未应用的更改。"},
    {"Marks the Appearance section's default values (the Definitive look) as changes; Apply commits them. Quality, "
     "anti-aliasing, filtering, resolution and the frame limit stay as they are.",
     "将「外观」分区的默认值（原版外观）标记为待应用更改；选择「应用」生效。画质、抗锯齿、过滤、分辨率和帧率限制保持不变。"},
    {"Marks the default values of World filtering, Quality, anti-aliasing and the Appearance section as changes; "
     "Apply commits them. The window mode, resolution and frame limit stay as they are.",
     "将场景纹理过滤、画质、抗锯齿和「外观」分区的默认值标记为待应用更改；选择「应用」生效。"
     "窗口模式、分辨率和帧率限制保持不变。"},
    {"Keys: Up/Down choose    Left/Right change    Enter select    Tab next page    Esc or F10 close\n"
     "Mouse: point at a row, click it or its < > arrows, click a page name, wheel scrolls    Pad: L1/R1 pages",
     "按键：↑↓ 选择    ←→ 更改    Enter 确认    Tab 下一页    Esc 或 F10 关闭\n"
     "鼠标：指向某行查看下方提示，点击行或 < > 箭头更改，点击页面名称切换，滚轮滚动    手柄：L1/R1 切换页面"},
    // Controls rows.
    {"Controls", "控制"},
    {"Edit controls", "编辑控制"},
    {"Controls size", "按键大小"},
    {"Controls opacity", "按键不透明度"},
    {"Button haptics", "按键触感"},
    {"Editor snapping", "编辑器对齐"},
    {"Pad with controller", "连接手柄时显示按键"},
    {"Small", "小"},
    {"Medium", "中"},
    {"Large", "大"},
    {"hidden", "隐藏"},
    {"on", "开"},
};

void fill_builtin(int lang) {
    auto &t = table(lang);
    if (!t.empty())
        return;
    for (const auto &p : (lang == 2 ? kChinese : kRussian))
        t.emplace(p[0], p[1]);
}

int decide() {
    if (const char *e = recomp_env("MENU_LANG")) {
        if (!strncmp(e, "ru", 2))
            return 1;
        if (!strncmp(e, "zh", 2) || !strncmp(e, "cn", 2))
            return 2;
        return 0;
    }
    char lang[64] = {};
    if (!recomp_registry_find_string("Language", lang, sizeof lang))
        return 0;
    if (strstr(lang, "Russian") || strstr(lang, "russian") || !strncmp(lang, "ru", 2))
        return 1;
    if (strstr(lang, "Chinese") || strstr(lang, "chinese") || !strncmp(lang, "zh", 2) || !strncmp(lang, "cn", 2))
        return 2;
    return 0;
}

// "40 FPS", "screen (120 FPS)", "maximum (960 FPS)", "Applied 2 changes." ...
std::string by_pattern(const std::string &s) {
    std::smatch m;
    static const std::regex fps("^(\\d+) FPS$"), screen("^screen \\((\\d+) FPS\\)$"),
        maximum("^maximum \\((\\d+) FPS\\)$"), applied("^Applied (\\d+) changes?\\.$"),
        applied_of("^Applied (\\d+) of (\\d+) changes\\.$"), saved("^Saved (\\d+) changes?\\.$"),
        saved_of("^Saved (\\d+) of (\\d+) changes\\.$"), not_saved("^(\\d+) changes? not saved: Save or Discard\\.$"),
        restart_wait("^Restart the game to use (\\d+) changes? waiting for a restart\\.$"),
        pending("^(\\d+) changes? not applied yet: choose Apply or Discard \\(Esc discards\\)\\.$"),
        marked("^(.*) defaults marked; choose Apply to use them\\.$"),
        restore_group("^Marks the default values of \"(.*)\" as changes; Apply commits them, Discard forgets them\\. "
                      "Other sections stay as they are\\.$");
    static const std::regex save_del("^Delete save \"(.*)\"$"), save_again("^Press again to delete \"(.*)\"\\.?$"),
        save_moved("^Moved \"(.*)\" to the Trash\\.$"), save_failed("^Could not move \"(.*)\" to the Trash\\.$");
    static const std::regex restart_n("^Restart the game to use (\\d+) changes? marked \"restart\"\\.$");
    if (std::regex_match(s, m, saved))
        return "Сохранено изменений: " + m[1].str() + ".";
    if (std::regex_match(s, m, saved_of))
        return "Сохранено " + m[1].str() + " из " + m[2].str() + ".";
    if (std::regex_match(s, m, not_saved))
        return "Не сохранено изменений: " + m[1].str() + " — «Сохранить» или «Отменить».";
    if (std::regex_match(s, m, restart_wait))
        return "Перезапустите игру, чтобы применить изменения: " + m[1].str() + ".";
    if (std::regex_match(s, m, restart_n))
        return "Перезапустите игру, чтобы применить изменения с пометкой «перезапуск»: " + m[1].str() + ".";
    if (std::regex_match(s, m, save_del))
        return "Удалить сохранение «" + m[1].str() + "»";
    if (std::regex_match(s, m, save_again))
        return "Нажмите ещё раз, чтобы удалить «" + m[1].str() + "»";
    if (std::regex_match(s, m, save_moved))
        return "«" + m[1].str() + "» перемещено в Корзину.";
    if (std::regex_match(s, m, save_failed))
        return "Не удалось переместить «" + m[1].str() + "» в Корзину.";
    if (std::regex_match(s, m, fps))
        return m[1].str() + " к/с";
    if (std::regex_match(s, m, screen))
        return "экран (" + m[1].str() + " к/с)";
    if (std::regex_match(s, m, maximum))
        return "максимум (" + m[1].str() + " к/с)";
    if (std::regex_match(s, m, applied))
        return "Применено изменений: " + m[1].str() + ".";
    if (std::regex_match(s, m, applied_of))
        return "Применено " + m[1].str() + " из " + m[2].str() + ".";
    if (std::regex_match(s, m, pending))
        return "Не применено изменений: " + m[1].str() + ". Выберите «Применить» или «Отменить» (Esc отменяет).";
    if (std::regex_match(s, m, marked))
        return "Значения по умолчанию для «" + mods_menu_tr(m[1].str()) + "» отмечены; нажмите «Применить».";
    if (std::regex_match(s, m, restore_group))
        return "Отмечает значения раздела «" + mods_menu_tr(m[1].str()) +
               "» по умолчанию как изменения; «Применить» их включает, «Отменить» забывает. Другие разделы не меняются.";
    return s;
}
// The Chinese version of by_pattern: the same English strings, with numbers kept as they are.
std::string by_pattern_zh(const std::string &s) {
    std::smatch m;
    static const std::regex fps("^(\\d+) FPS$"), screen("^screen \\((\\d+) FPS\\)$"),
        maximum("^maximum \\((\\d+) FPS\\)$"), applied("^Applied (\\d+) changes?\\.$"),
        applied_of("^Applied (\\d+) of (\\d+) changes\\.$"), saved("^Saved (\\d+) changes?\\.$"),
        saved_of("^Saved (\\d+) of (\\d+) changes\\.$"), not_saved("^(\\d+) changes? not saved: Save or Discard\\.$"),
        restart_wait("^Restart the game to use (\\d+) changes? waiting for a restart\\.$"),
        pending("^(\\d+) changes? not applied yet: choose Apply or Discard \\(Esc discards\\)\\.$"),
        marked("^(.*) defaults marked; choose Apply to use them\\.$"),
        restore_group("^Marks the default values of \"(.*)\" as changes; Apply commits them, Discard forgets them\\. "
                      "Other sections stay as they are\\.$");
    static const std::regex save_del("^Delete save \"(.*)\"$"), save_again("^Press again to delete \"(.*)\"\\.?$"),
        save_moved("^Moved \"(.*)\" to the Trash\\.$"), save_failed("^Could not move \"(.*)\" to the Trash\\.$");
    static const std::regex restart_n("^Restart the game to use (\\d+) changes? marked \"restart\"\\.$");
    if (std::regex_match(s, m, saved))
        return "已保存 " + m[1].str() + " 项更改。";
    if (std::regex_match(s, m, saved_of))
        return "已保存 " + m[1].str() + " / " + m[2].str() + " 项更改。";
    if (std::regex_match(s, m, not_saved))
        return "有 " + m[1].str() + " 项更改未保存：请选择「保存」或「放弃」。";
    if (std::regex_match(s, m, restart_wait))
        return "重启游戏以应用 " + m[1].str() + " 项等待重启的更改。";
    if (std::regex_match(s, m, restart_n))
        return "重启游戏以应用 " + m[1].str() + " 项标记为「需重启」的更改。";
    if (std::regex_match(s, m, save_del))
        return "删除存档「" + m[1].str() + "」";
    if (std::regex_match(s, m, save_again))
        return "再次按下以删除「" + m[1].str() + "」";
    if (std::regex_match(s, m, save_moved))
        return "已将「" + m[1].str() + "」移到废纸篓。";
    if (std::regex_match(s, m, save_failed))
        return "无法将「" + m[1].str() + "」移到废纸篓。";
    if (std::regex_match(s, m, fps))
        return m[1].str() + " 帧/秒";
    if (std::regex_match(s, m, screen))
        return "屏幕 (" + m[1].str() + " 帧/秒)";
    if (std::regex_match(s, m, maximum))
        return "最大 (" + m[1].str() + " 帧/秒)";
    if (std::regex_match(s, m, applied))
        return "已应用 " + m[1].str() + " 项更改。";
    if (std::regex_match(s, m, applied_of))
        return "已应用 " + m[1].str() + " / " + m[2].str() + " 项更改。";
    if (std::regex_match(s, m, pending))
        return "有 " + m[1].str() + " 项更改尚未应用：请选择「应用」或「放弃」（Esc 放弃）。";
    if (std::regex_match(s, m, marked))
        return "已标记「" + mods_menu_tr(m[1].str()) + "」的默认值；选择「应用」以生效。";
    if (std::regex_match(s, m, restore_group))
        return "将「" + mods_menu_tr(m[1].str()) +
               "」分区的默认值标记为待应用更改；「应用」生效，「放弃」忽略。其他分区保持不变。";
    return s;
}
} // namespace

int mods_menu_lang() {
    mods_menu_russian(); // decides g_lang once under g_mu
    return g_lang;
}

bool mods_menu_russian() {
    std::lock_guard lock(g_mu);
    if (g_lang < 0) {
        g_lang = decide();
        std::printf("mods: settings menu language: %s\n",
                    g_lang == 2 ? "Chinese" : g_lang == 1 ? "Russian (the game's)" : "English");
        std::fflush(stdout);
    }
    return g_lang == 1;
}

bool mods_menu_chinese() {
    return mods_menu_lang() == 2;
}

void mods_menu_tr_add(const std::string &en, const std::string &ru) {
    if (en.empty() || ru.empty())
        return;
    std::lock_guard lock(g_mu);
    fill_builtin(1);
    table(1)[en] = ru;
}

void mods_menu_tr_add_choices(const std::string &en, const std::string &ru) {
    size_t a = 0, b = 0;
    while (a <= en.size() && b <= ru.size()) {
        const size_t ea = en.find('|', a), rb = ru.find('|', b);
        mods_menu_tr_add(en.substr(a, ea == std::string::npos ? std::string::npos : ea - a),
                         ru.substr(b, rb == std::string::npos ? std::string::npos : rb - b));
        if (ea == std::string::npos || rb == std::string::npos)
            break;
        a = ea + 1, b = rb + 1;
    }
}

void mods_menu_tr_add_zh(const std::string &en, const std::string &zh) {
    if (en.empty() || zh.empty())
        return;
    std::lock_guard lock(g_mu);
    fill_builtin(2);
    table(2)[en] = zh;
}

void mods_menu_tr_add_zh_choices(const std::string &en, const std::string &zh) {
    size_t a = 0, b = 0;
    while (a <= en.size() && b <= zh.size()) {
        const size_t ea = en.find('|', a), zb = zh.find('|', b);
        mods_menu_tr_add_zh(en.substr(a, ea == std::string::npos ? std::string::npos : ea - a),
                            zh.substr(b, zb == std::string::npos ? std::string::npos : zb - b));
        if (ea == std::string::npos || zb == std::string::npos)
            break;
        a = ea + 1, b = zb + 1;
    }
}

std::string mods_menu_tr(const std::string &en) {
    const int lang = mods_menu_lang();
    if (en.empty() || lang == 0)
        return en;
    {
        std::lock_guard lock(g_mu);
        fill_builtin(lang);
        auto it = table(lang).find(en);
        if (it != table(lang).end())
            return it->second;
    }
    std::string out = lang == 2 ? by_pattern_zh(en) : by_pattern(en);
    if (out == en && std::getenv("RECOMP_MENU_TR_LOG")) {
        static std::mutex log_mu;
        static std::map<std::string, int> told;
        std::lock_guard lock(log_mu);
        if (!told[en]++) {
            std::printf("mods: settings menu: no %s for \"%s\"\n", lang == 2 ? "Chinese" : "Russian", en.c_str());
            std::fflush(stdout);
        }
    }
    return out;
}
