#ifndef APPDATA_H
#define APPDATA_H

#include <QCoreApplication>
#include <QDir>

inline QString appDataDirectory()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("Data"));
}

#endif
