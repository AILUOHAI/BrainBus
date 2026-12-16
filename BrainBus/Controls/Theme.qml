pragma Singleton
import QtQuick

// Единая тема приложения: все цвета, размеры и шрифты - только отсюда.
// Поменять вид всего приложения = поменять значение здесь.
QtObject {
    // ── Фоны ──────────────────────────────────────────────────────────────────
    readonly property color window:        "#2C2F32"   // окно (под фоновой картинкой)
    readonly property color sidebar:       "#E9171819" // левая полоса со значками
    readonly property color panel:         "#20252B"   // большая панель вкладки
    readonly property color surface:       "#1A1F24"   // левое меню / рамка страницы
    readonly property color card:          "#12161A"   // карточка, строка настройки
    readonly property color cardAlt:       "#161B20"   // чередование строк таблиц
    readonly property color plate:         "#252D35"   // подложка группы (Plate): светлее фона, с тенью
    readonly property color tipPlate:      "#303A45"   // табличка-подсказка: светлее подложки, без рамки, с тенью
    readonly property color plateLine:     "#313B45"   // линия между строками на подложке
    readonly property int toolButtonW:     58          // крупная кнопка панели инструментов (значок + подпись)
    readonly property int toolButtonH:     52
    readonly property int plateGap:        12          // щель между подложками (одна на всех вкладках)
    readonly property int platePad:        14          // поле внутри подложки
    readonly property color gaugeHubTop:    "#35414D"   // центр прибора: в тоне подложки, светлее её (верх)
    readonly property color gaugeHubBottom: "#2A333D"   // центр прибора (низ)
    readonly property color field:         "#1F2830"   // поле ввода
    readonly property color plot:          "#0D1117"   // фон графиков

    // ── Рамки ─────────────────────────────────────────────────────────────────
    readonly property color border:        "#2C353D"
    readonly property color borderFocus:   "#2A5C68"
    readonly property color borderGrid:    "#1E2830"

    // ── Текст ─────────────────────────────────────────────────────────────────
    readonly property color text:          "#E7ECEF"   // основной
    readonly property color textSecondary: "#99A6B2"   // подписи
    readonly property color textMuted:     "#596B78"   // пояснения, неактивное
    readonly property color textHint:      "#3C4A55"   // подсказка в пустом поле

    // ── Акцент и состояния ────────────────────────────────────────────────────
    readonly property color accent:        "#2A5C68"
    readonly property color accentHover:   "#357080"
    readonly property color accentPressed: "#1D483A"
    readonly property color accentBright:  "#6DC0C6"
    readonly property color accentBorder:  "#4A8E95"   // обводка главной / выбранной кнопки (тусклее accentBright)
    readonly property color ok:            "#4FC861"
    readonly property color warning:       "#F0A830"
    readonly property color error:         "#E05050"
    readonly property color errorSurface:  "#2B1E20"
    readonly property color errorBorder:   "#5A2A2A"
    readonly property color plotLine:      "#3B8FD4"

    // ── Кнопки ────────────────────────────────────────────────────────────────
    readonly property color buttonBg:            "#2A3540"
    readonly property color buttonHover:         "#354043"
    readonly property color buttonPressed:       "#303535"
    readonly property color buttonText:          "#C8D8DB"
    readonly property color buttonDisabledBg:    "#212B34"
    readonly property color buttonDisabledBorder:"#2D3942"
    readonly property color buttonDisabledText:  "#7F8F93"
    // плоская кнопка меню
    readonly property color flatHover:           "#222A31"
    readonly property color flatPressed:         "#26313A"
    readonly property color flatChecked:         "#2A343D"
    readonly property color flatCheckedBorder:   "#3B4A55"
    readonly property color flatText:            "#98A6B3"
    // опасное действие (обнулить, сбросить)
    readonly property color dangerBg:            "#3A2226"
    readonly property color dangerHover:         "#4A2A2F"

    // ── Размеры ───────────────────────────────────────────────────────────────
    readonly property int radiusSmall:   4
    readonly property int radius:        6
    readonly property int radiusLarge:   8
    readonly property int plateRadius:   14   // подложки: круглее (владелец 2026-11-10: «средний радиус»)
    readonly property int spacingSmall:  4
    readonly property int spacing:       8
    readonly property int spacingLarge:  16
    readonly property int padding:       14
    readonly property int rowHeight:     52    // строка настройки
    readonly property int menuWidth:     202   // левое меню вкладки
    readonly property int actionWidth:   190   // левая панель страницы (Читать/Отправить/Сохранить)
    readonly property int contentMaxWidth: 620 // ширина колонки настроек

    // высота кнопок трёх размеров
    readonly property int buttonLarge:   44
    readonly property int buttonMedium:  34
    readonly property int buttonSmall:   28

    // элементы управления - одной ширины во всём приложении (не числа во вкладках):
    readonly property int controlWidth:      300   // выпадающий список в строке настройки
    readonly property int controlWidthSmall: 180   // выпадающий список в строке таблицы / панели
    readonly property int buttonWidth:       170   // кнопка действия (MediumButton)
    readonly property int buttonWidthWide:   260   // главное действие вкладки (автонастройка)
    readonly property int fieldWidth:        120   // поле значения (InputField)
    readonly property int labeledFieldWidth: 160   // поле с подписью сверху (LabeledField)

    // приборы (Gauge) - везде одного размера, ряд от левого края с одним шагом; больше приборов - ряд
    // растёт вправо, сами приборы не сжимаются
    readonly property int gaugeWidth:    270
    readonly property int gaugeHeight:   300
    readonly property int gaugeGap:      24

    // ── Шрифты ────────────────────────────────────────────────────────────────
    readonly property string fontFamily: "Segoe UI"
    readonly property string monoFamily: "Consolas"

    readonly property int fontTiny:      11
    readonly property int fontSmall:     12
    readonly property int fontNormal:    13
    readonly property int fontBody:      14
    readonly property int fontLarge:     16
    readonly property int fontValue:     18
    readonly property int fontTitle:     22
    readonly property int fontHeader:    28
}
