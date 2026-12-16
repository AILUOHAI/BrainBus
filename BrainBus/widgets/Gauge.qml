import QtQuick
import QtQuick.Effects
import QtQuick.Templates as T
import BrainBus.Controls

// Прибор (картинка шкалы resources/images/Shcala.png, центр рисуется кругом): дуга заполняется от начала
// шкалы до значения (−135°..+135° от верха, по часовой; цвет - как Duga), белая метка на её конце
// смотрит в центр; на тонком кольце - риски, снаружи - подписи шкалы с «круглым» шагом (step, 0 - сам);
// в центре - значение и под ним единицы (вместе - ровно по центру круга).
// Движение: одно положение pos (0..1) - от него и дуга, и метка: они не могут разъехаться.
// Дугу рисует видеокарта (views/GaugeArc); раньше был Shape - он отставал от метки и грузил процессор.
//
//   Gauge { title: qsTr("ОЖ"); value: 86.5; min: -40; max: 150; unit: "°C" }
Item {
    id: root

    property string title: ""
    property real value: 0
    property real min: 0
    property real max: 100
    property real step: 0          // шаг подписей шкалы; 0 - около 5 делений
    property string unit: ""
    property int decimals: 1
    property bool valid: true      // нет данных - прочерк, метка не видна
    // Блок взял значение замены (датчик неисправен): число и дуга жёлтые, под числом «замена»,
    // при наведении - причина (note)
    property bool substitute: false
    property string note: ""

    implicitWidth: 280
    implicitHeight: 280 + titleH

    readonly property real titleH: title !== "" ? 30 : 0
    readonly property real pad: 26                 // место под подписи шкалы снаружи кольца
    readonly property real s: Math.min(width, height - titleH)
    readonly property real k: Math.max(0.1, (s - 2 * pad) / 301)   // масштаб картинок (шкала - 301 px)
    readonly property real frac: Math.max(0, Math.min(1, (value - min) / Math.max(1e-9, max - min)))
    // положение дуги и метки. Без «доезда»: значение приходит 20 раз в секунду и показывается сразу -
    // прибор не отстаёт; плавный доезд (анимация 60 кадров в секунду на 10 приборах) удваивал нагрузку
    // на процессор (замер 2026-11-13: 44 % ядра против 21 %)
    readonly property real pos: valid ? frac : 0

    function niceStep(span) {
        const raw = span / 5
        const p = Math.pow(10, Math.floor(Math.log(raw) / Math.LN10))
        const m = raw / p
        return (m < 1.5 ? 1 : m < 3 ? 2 : m < 7 ? 5 : 10) * p
    }
    readonly property real tickStep: step > 0 ? step : niceStep(Math.max(1e-9, max - min))
    readonly property var ticks: {
        const out = []
        const first = Math.ceil(min / tickStep - 1e-9)
        for (let i = first; i * tickStep <= max + tickStep * 1e-6 && out.length < 40; i++) out.push(i * tickStep)
        return out
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 0
        visible: root.title !== ""
        text: root.title
        color: Theme.textSecondary
        font.pixelSize: Theme.fontLarge
        font.bold: true
    }

    Item {
        id: face
        x: (root.width - root.s) / 2 + root.pad
        y: root.titleH + root.pad
        width: 301 * root.k
        height: 274 * root.k

        Image {   // шкала (кольцо с разрывом внизу)
            x: 0
            y: 0
            width: 301 * root.k
            height: 274 * root.k
            source: "../resources/images/Shcala.png"
            smooth: true
        }
        // дуга значения: от начала шкалы до значения (под центром - видна полоса по краю)
        GaugeArc {
            x: 0
            y: 0
            width: 301 * root.k     // квадрат: центр дуги - центр шкалы (150.5, 150.5)
            height: 301 * root.k
            start: -135
            sweep: root.valid ? 270 * root.pos : 0
            radius: 120 * root.k
            thickness: 34 * root.k
            color: root.substitute ? Theme.warning : "#2E6A86"
        }
        // центр: в тоне подложки (Theme.plate), чуть светлее её, сверху светлее - выпуклый; тень вниз
        // (владелец 2026-11-10: картинка ZentProb была тёмной, после осветления - серой, «не в тон»)
        Rectangle {
            // на 5 % меньше прежних 250 (владелец 2026-11-10) - у всех приборов приложения
            x: (150.5 - 118.75) * root.k
            y: (150.5 - 118.75) * root.k
            width: 237.5 * root.k
            height: 237.5 * root.k
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.gaugeHubTop }
                GradientStop { position: 1.0; color: Theme.gaugeHubBottom }
            }
            layer.enabled: true
            layer.effect: MultiEffect {
                shadowEnabled: true
                shadowColor: "#E0000000"
                shadowBlur: 0.9
                shadowVerticalOffset: 5
                shadowHorizontalOffset: 2
            }
        }
        // метка значения на конце дуги - по радиусу, к центру
        Item {
            visible: root.valid
            x: 150.5 * root.k
            y: 150.5 * root.k
            rotation: -135 + 270 * root.pos
            Rectangle {
                x: -3.5 * root.k
                y: -137 * root.k
                width: 7 * root.k
                height: 36 * root.k
                radius: width / 2
                color: "#EFE6E9"
            }
        }
        // риски напротив подписей: от тонкого белого кольца внутрь
        Repeater {
            model: root.ticks
            delegate: Item {
                required property real modelData
                x: 150.5 * root.k
                y: 150.5 * root.k
                rotation: -135 + 270 * (modelData - root.min) / Math.max(1e-9, root.max - root.min)
                Rectangle {
                    x: -width / 2
                    y: -150 * root.k
                    width: 1.5
                    height: 10 * root.k
                    color: "#BDB5B5"   // цвет тонкого кольца Shcala.png
                    antialiasing: true
                }
            }
        }
        // подписи шкалы по внешнему краю кольца
        Repeater {
            model: root.ticks
            delegate: Text {
                required property real modelData
                readonly property real a: (-135 + 270 * (modelData - root.min) / Math.max(1e-9, root.max - root.min)) * Math.PI / 180
                readonly property real r: 150.5 * root.k + 13
                x: 150.5 * root.k + r * Math.sin(a) - width / 2
                y: 150.5 * root.k - r * Math.cos(a) - height / 2
                text: Number(modelData.toFixed(root.tickStep < 1 ? 1 : 0)).toString()
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
            }
        }
        // значение и единицы под ним - вместе ровно по центру круга
        Column {
            x: 150.5 * root.k - width / 2
            y: 150.5 * root.k - height / 2 + 10 * root.k   // чуть ниже центра - на глаз ровнее
            spacing: -4 * root.k
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.valid ? root.value.toFixed(root.decimals) : "—"
                color: root.valid && root.substitute ? Theme.warning : Theme.text
                font.pixelSize: Math.max(14, 54 * root.k)
                font.bold: true
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: root.unit !== ""
                text: root.unit
                color: Theme.textSecondary
                font.pixelSize: Math.max(12, 40 * root.k)
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: root.valid && root.substitute
                text: qsTr("substitute")
                color: Theme.warning
                font.pixelSize: Math.max(11, 24 * root.k)
            }
        }
    }
    // причина замены - при наведении
    HoverHandler { id: hover }
    T.ToolTip {
        visible: hover.hovered && root.valid && root.substitute && root.note !== ""
        x: (root.width - width) / 2
        y: root.titleH
        delay: 300
        padding: 8
        contentItem: Text {
            text: root.note
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
            width: Math.min(implicitWidth, 260)
        }
        background: Rectangle {
            radius: Theme.radiusSmall
            color: Theme.card
            border.color: Theme.warning
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:310;width:280}
}
##^##*/
