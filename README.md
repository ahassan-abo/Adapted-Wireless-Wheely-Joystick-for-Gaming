# Smart Joystick – mein Projekt

Ich erweitere den vorhandenen Bluetooth-Joystick um einen Taster für den Wechsel zwischen WASD und Maussteuerung, zwei Puck-Taster und eine anpassbare Rohrklemme.

## Stand der 60-%-Präsentation

- Zwei Gehäuseentwürfe erstellt und als Prototypen gedruckt.
- Die Klemme hat bei einem ersten Test gehalten.
- Ein Puck ist verbunden; der Linksklick am Mac wurde erfolgreich getestet.
- Moduswechsel, zweiter Puck und Windows müssen noch praktisch geprüft werden.

## Meine Dateien

- [Präsentation](01_Praesentation.pptx)
- [Kurzdokumentation und Eigenanteil](02_Kurzdokumentation.txt)
- [CAD-Dateien und STL-Modelle](03_CAD_Entwuerfe_und_STL.zip)
- [Hinweise zu den CAD-Dateien](03_CAD_Hinweise.txt)
- [Programmcode](04_Programmcode.zip)

Die OpenSCAD-Dateien der Entwürfe liegen auch einzeln im Hauptordner. Die Grundform wird als STL importiert und ist daher nicht vollständig parametrisch.

---

## Ursprüngliches Projekt

# Adapted Wireless Wheely Joystick for Gaming
(Fork of Project Custom-Game-Station of ASSIST HEIDI course SS22026)

This is a prototype of a wheelchair joystick adapted as a wireless (Bluetooth LE) gaming controller.
An additional wireless button ([Puck-js](https://www.puck-js.com/)) changes the operation mode (<kbd>w</kbd><kbd>a</kbd><kbd>s</kbd><kbd>d</kbd>-keys or mouse movement).
By the default the wasd keys are sent depending on the tilt level of the joystick. When the button is pressed and held, mouse movements are sent accordingly.

![](./Photos/Wireless-Wheely-Joystick-with-Wireless-Knee-Button.png)

## Demo Video

The [demonstration video](./Photos/Wireless-Wheely-Joystick-with-Wireless-Knee-Button-for-Gaming1_subtitled.m4v) shows the controller in action.

## Setup

 Check the [User Manual](./User%20Manual/README.md) for setup instructions and operation modes.
 If you are interested in technical details check [TechnicalDocumentation.pdf](./TechnicalDocumentation.pdf)
