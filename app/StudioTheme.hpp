#pragma once

#include <QApplication>
#include <QPalette>
#include <QString>

namespace dvstudio::ui {

inline QPalette palette(bool dark) {
    QPalette result;
    const QColor window = dark ? QColor("#0b1220") : QColor("#f3f6fb");
    const QColor panel = dark ? QColor("#111c2e") : QColor("#ffffff");
    const QColor text = dark ? QColor("#e6eef8") : QColor("#18283d");
    const QColor muted = dark ? QColor("#91a4bb") : QColor("#63758b");
    const QColor accent = dark ? QColor("#258bfa") : QColor("#1976d2");

    result.setColor(QPalette::Window, window);
    result.setColor(QPalette::WindowText, text);
    result.setColor(QPalette::Base, panel);
    result.setColor(QPalette::AlternateBase, dark ? QColor("#142238") : QColor("#f7f9fc"));
    result.setColor(QPalette::Text, text);
    result.setColor(QPalette::Button, panel);
    result.setColor(QPalette::ButtonText, text);
    result.setColor(QPalette::Highlight, accent);
    result.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    result.setColor(QPalette::PlaceholderText, muted);
    return result;
}

inline QString styleSheet(bool dark) {
    const QString background = dark ? "#0b1220" : "#f3f6fb";
    const QString panel = dark ? "#111c2e" : "#ffffff";
    const QString panelAlt = dark ? "#16243a" : "#f8fafd";
    const QString control = dark ? "#17263b" : "#ffffff";
    const QString border = dark ? "#26364d" : "#dce5ef";
    const QString text = dark ? "#e6eef8" : "#18283d";
    const QString muted = dark ? "#91a4bb" : "#63758b";
    const QString accent = dark ? "#258bfa" : "#1976d2";
    const QString accentHover = dark ? "#1675dd" : "#1265b5";
    const QString hover = dark ? "#1e3048" : "#edf5fc";
    const QString selected = dark ? "#1d4770" : "#d9ebfc";

    QString css = QStringLiteral(R"(
QWidget {
    color: @TEXT@;
    font-family: "Segoe UI";
    font-size: 9pt;
}
QMainWindow, QWidget#appRoot {
    background: @BACKGROUND@;
}
QWidget#surfacePanel {
    background: @PANEL@;
    border: 1px solid @BORDER@;
    border-radius: 12px;
}
QLabel#brandTitle {
    color: @TEXT@;
    font-size: 19pt;
    font-weight: 700;
}
QLabel#brandSubtitle, QLabel#brandMeta, QLabel#summaryText {
    color: @MUTED@;
}
QLabel#brandSubtitle {
    font-size: 9pt;
}
QLabel#brandMeta {
    font-size: 8pt;
    font-weight: 700;
    letter-spacing: 1px;
}
QLabel#sectionTitle {
    color: @MUTED@;
    font-size: 8pt;
    font-weight: 700;
    letter-spacing: 1px;
    padding-bottom: 3px;
}
QLabel#compatibility {
    background: @PANEL_ALT@;
    border: 1px solid @BORDER@;
    border-radius: 7px;
    padding: 8px 10px;
}
QPushButton {
    background: @CONTROL@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    border-radius: 7px;
    padding: 7px 12px;
    font-weight: 600;
}
QPushButton:hover {
    background: @HOVER@;
    border-color: @ACCENT@;
}
QPushButton:pressed {
    background: @SELECTED@;
}
QPushButton#primaryAction {
    background: @ACCENT@;
    color: #ffffff;
    border: 1px solid @ACCENT@;
}
QPushButton#primaryAction:hover {
    background: @ACCENT_HOVER@;
    border-color: @ACCENT_HOVER@;
}
QComboBox, QSpinBox, QLineEdit {
    background: @CONTROL@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    border-radius: 6px;
    padding: 6px 8px;
    min-height: 18px;
    selection-background-color: @ACCENT@;
}
QComboBox:hover, QSpinBox:hover, QLineEdit:hover {
    border-color: @ACCENT@;
}
QComboBox QAbstractItemView {
    background: @PANEL@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    selection-background-color: @SELECTED@;
}
QCheckBox {
    spacing: 7px;
}
QCheckBox::indicator {
    width: 15px;
    height: 15px;
}
QTableWidget {
    background: @PANEL@;
    alternate-background-color: @PANEL_ALT@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    border-radius: 8px;
    gridline-color: @BORDER@;
    selection-background-color: @SELECTED@;
    selection-color: @TEXT@;
}
QHeaderView::section {
    background: @PANEL_ALT@;
    color: @MUTED@;
    border: none;
    border-bottom: 1px solid @BORDER@;
    padding: 8px 6px;
    font-weight: 700;
}
QTableCornerButton::section {
    background: @PANEL_ALT@;
    border: none;
}
QSplitter::handle {
    background: transparent;
    width: 8px;
}
QStatusBar {
    background: @PANEL@;
    color: @MUTED@;
    border-top: 1px solid @BORDER@;
}
QToolTip {
    background: @PANEL@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    padding: 6px 8px;
}
)").trimmed();

    css.replace("@BACKGROUND@", background);
    css.replace("@PANEL@", panel);
    css.replace("@PANEL_ALT@", panelAlt);
    css.replace("@CONTROL@", control);
    css.replace("@BORDER@", border);
    css.replace("@TEXT@", text);
    css.replace("@MUTED@", muted);
    css.replace("@ACCENT@", accent);
    css.replace("@ACCENT_HOVER@", accentHover);
    css.replace("@HOVER@", hover);
    css.replace("@SELECTED@", selected);
    return css;
}

} // namespace dvstudio::ui
