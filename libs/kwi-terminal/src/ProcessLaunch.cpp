// SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL

#include "ProcessLaunch.h"

#include <KLocalizedString>
#include <KUser>
#include <QDir>
#include <QFileInfo>
#include <QStringView>
#include <algorithm>

namespace
{
bool hasKwiTerminfo(const QString &directory)
{
    if (!directory.startsWith(QLatin1Char('/'))) {
        return false;
    }

    const QFileInfo entry{directory + QStringLiteral("/x/xterm-kwi")};

    return entry.isFile() && entry.isReadable() && entry.size() > 0;
}

bool prepareTerminfo(QProcessEnvironment &environment, const QMap<QString, std::optional<QString>> &overrides)
{
    const auto term = overrides.constFind(QStringLiteral("TERM"));

    if (term != overrides.cend() && term.value() != QStringLiteral("xterm-kwi") && term.value() != QStringLiteral("kwi")) {
        return false;
    }

    const auto value = [&environment, &overrides](const QString &name) {
        const auto it = overrides.constFind(name);

        return it == overrides.cend() ? environment.value(name) : it.value().value_or(QString{});
    };

    const auto home = value(QStringLiteral("HOME"));
    auto paths = value(QStringLiteral("TERMINFO_DIRS")).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    paths.prepend(value(QStringLiteral("TERMINFO")));

    if (!home.isEmpty()) {
        paths.append(home + QStringLiteral("/.terminfo"));
    }

    paths.append({QStringLiteral("/etc/terminfo"), QStringLiteral("/lib/terminfo"), QStringLiteral("/usr/share/terminfo")});

    if (std::ranges::any_of(paths, hasKwiTerminfo)) {
        return true;
    }

#ifdef KWI_TERMINFO_DIR
    // ncurses doesn't use XDG_DATA_DIRS.
    const QString installed{QStringLiteral(KWI_TERMINFO_DIR)};

    if (!overrides.contains(QStringLiteral("TERMINFO_DIRS")) && hasKwiTerminfo(installed)) {
        environment.insert(QStringLiteral("TERMINFO_DIRS"), installed + QLatin1Char(':') + environment.value(QStringLiteral("TERMINFO_DIRS")));

        return true;
    }
#endif

    return false;
}
}

namespace Kwi
{
QString systemShell(const QProcessEnvironment &environment)
{
    QString shell{environment.value(QStringLiteral("SHELL"))};

    if (shell.isEmpty()) {
        shell = KUser{}.shell();
    }

    return shell.isEmpty() ? QStringLiteral("/bin/sh") : shell;
}

QMap<QString, std::optional<QString>> TerminalLaunch::resolvedEnvironmentChanges(bool hasKwiTerminfo) const
{
    QMap<QString, std::optional<QString>> result{{QStringLiteral("TERM"), hasKwiTerminfo ? QStringLiteral("xterm-kwi") : QStringLiteral("xterm-256color")},
                                                 {QStringLiteral("COLORTERM"), QStringLiteral("truecolor")},
                                                 {QStringLiteral("TERM_PROGRAM"), QStringLiteral("kwi")},
                                                 {QStringLiteral("COLUMNS"), std::nullopt},
                                                 {QStringLiteral("LINES"), std::nullopt},
                                                 {QStringLiteral("TERMCAP"), std::nullopt}};
    result.insert(environmentChanges);

    return result;
}

QString TerminalLaunch::validationError() const
{
    if ((!directory.isEmpty() && !QDir::isAbsolutePath(directory)) || directory.contains(QChar::Null)) {
        return i18nd("kwi-terminal", "A terminal's initial directory must be an absolute path.");
    }

    if (program.contains(QChar::Null) || std::ranges::any_of(arguments, [](const QString &argument) {
            return argument.contains(QChar::Null);
        })) {
        return i18nd("kwi-terminal", "The command contains a null character.");
    }

    const auto validAssignment = [](const QString &name, const QString &value) {
        return !name.isEmpty() && !name.contains(QChar::Null) && !name.contains(QLatin1Char('=')) && !value.contains(QChar::Null);
    };

    const auto inheritedNames = inheritedEnvironment.keys();

    if (std::ranges::any_of(inheritedNames, [&](const QString &name) {
            return !validAssignment(name, inheritedEnvironment.value(name));
        })) {
        return i18nd("kwi-terminal", "The terminal environment contains an invalid assignment.");
    }

    for (auto it = environmentChanges.cbegin(); it != environmentChanges.cend(); ++it) {
        if (!validAssignment(it.key(), it.value().value_or(QString{}))) {
            return i18nd("kwi-terminal", "The terminal environment contains an invalid assignment.");
        }
    }

    return {};
}

QProcessEnvironment TerminalLaunch::environment() const
{
    auto result = inheritedEnvironment;
    const bool available = prepareTerminfo(result, environmentChanges);
    const auto changes{resolvedEnvironmentChanges(available)};

    for (auto it = changes.cbegin(); it != changes.cend(); ++it) {
        if (it.value()) {
            result.insert(it.key(), *it.value());
        } else {
            result.remove(it.key());
        }
    }

    return result;
}

bool interactiveShellArguments(const QStringList &arguments)
{
    return std::ranges::all_of(arguments, [](const QString &argument) {
        if (argument == QLatin1String("--login") || argument == QLatin1String("--interactive") || argument == QLatin1String("--noprofile")
            || argument == QLatin1String("--norc") || argument == QLatin1String("--no-config") || argument == QLatin1String("--no-rcs")) {
            return true;
        }

        // Commands and script filenames are active work even in the shell's group.
        if (!argument.startsWith(QLatin1Char('-')) || argument.size() < 2) {
            return false;
        }

        return std::ranges::all_of(QStringView(argument).mid(1), [](QChar flag) {
            return flag == QLatin1Char('i') || flag == QLatin1Char('l');
        });
    });
}
}
