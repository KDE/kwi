// SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL

#include "TerminalColors.h"

#include <QByteArray>
#include <QColor>
#include <QFile>
#include <QIODevice>
#include <QObject>
#include <QPalette>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

class TerminalColorsTest : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

private Q_SLOTS:
    void loadsKonsoleColors();
};

// Color schemes load correctly without a GUI application.
void TerminalColorsTest::loadsKonsoleColors()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path{directory.filePath(QStringLiteral("test.colorscheme"))};
    QFile file{path};
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray contents{"[Foreground]\nColor=17,34,51\n[Background]\nColor=0,0,0\n[Color1]\nColor=201,34,56\n"};
    QCOMPARE(file.write(contents), contents.size());
    file.close();

    const auto palette = Kwi::loadTerminalPaletteFile(path, QPalette{});
    QVERIFY(palette);
    QCOMPARE(palette->colors.foreground, QColor(17, 34, 51));
    QCOMPARE(palette->colors.background, QColor(0, 0, 0));
    QCOMPARE(palette->colors.ansi.at(1), qRgb(201, 34, 56));
}

QTEST_GUILESS_MAIN(TerminalColorsTest)

#include "terminalcolorstest.moc"
