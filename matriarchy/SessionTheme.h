// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

// Remmina runs in a separate GTK process, including for headless ribbon launches.
inline bool prepareSessionTheme()
{
    QFile sheet(":/session.css");
    if (!sheet.open(QIODevice::ReadOnly)) return false;
    const auto state = qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + "/.local/state");
    QSettings palette(state + "/omarchy/current/theme/colors.toml", QSettings::IniFormat);
    QByteArray css = sheet.readAll();
    const auto insertAt = css.indexOf('\n') + 1;
    QByteArray definitions;
    const QRegularExpression hex("^#[0-9a-fA-F]{6}$");
    for (const auto &[key, fallback] : std::initializer_list<std::pair<const char *, const char *>>{
             {"background", "#221d16"}, {"foreground", "#e5e2dc"},
             {"selection", "#554732"}, {"accent", "#d8b479"}}) {
        auto color = palette.value(key).toString();
        if (!hex.match(color).hasMatch()) color = QString::fromLatin1(fallback);
        definitions += QByteArray("@define-color kinfolk_") + key + " " + color.toLatin1() + ";\n";
    }
    css.insert(insertAt, definitions);
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
             "/themes/KinfolkSession/gtk-3.0");
    if (!dir.mkpath(".")) return false;
    const auto path = dir.filePath("gtk.css");
    QFile installed(path);
    if (installed.open(QIODevice::ReadOnly) && installed.readAll() == css) return true;
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(css) == css.size() && file.commit();
}
