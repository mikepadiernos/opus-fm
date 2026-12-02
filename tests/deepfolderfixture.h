// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QList>
#include <QString>

#include <climits>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/**
 * A folder that can't be listed, even by root: folders nested under a root so
 * deep that the innermost one's path is longer than PATH_MAX. Its contents are
 * removed when the fixture goes out of scope, before the root's QTemporaryDir
 * is, since QDir can't remove paths that long.
 */
class TooDeepFolder
{
public:
    explicit TooDeepFolder(const QString &root)
        : m_root(root)
    {
        const QByteArray name(250, 'd');
        int fd = ::open(QFile::encodeName(root).constData(), O_RDONLY | O_DIRECTORY);
        if (fd < 0) {
            return;
        }
        QString path = root;
        while (path.size() <= PATH_MAX) {
            if (::mkdirat(fd, name.constData(), 0700) != 0) {
                ::close(fd);
                return;
            }
            const int next = ::openat(fd, name.constData(), O_RDONLY | O_DIRECTORY);
            ::close(fd);
            if (next < 0) {
                return;
            }
            fd = next;
            path += u'/' + QString::fromLatin1(name);
        }
        ::close(fd);
        m_path = path;
    }

    ~TooDeepFolder()
    {
        const int fd = ::open(QFile::encodeName(m_root).constData(), O_RDONLY | O_DIRECTORY);
        if (fd < 0) {
            return;
        }
        removeTree(fd, QByteArray(250, 'd').constData());
        ::close(fd);
    }

    TooDeepFolder(const TooDeepFolder &) = delete;
    TooDeepFolder &operator=(const TooDeepFolder &) = delete;

    /// The innermost folder, or empty when it couldn't be created.
    QString path() const
    {
        return m_path;
    }

private:
    static void removeTree(int parent, const char *name)
    {
        const int fd = ::openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        if (fd >= 0) {
            if (DIR *dir = ::fdopendir(::dup(fd))) {
                QList<QByteArray> children;
                while (const dirent *entry = ::readdir(dir)) {
                    const QByteArray child(entry->d_name);
                    if (child != "." && child != "..") {
                        children.append(child);
                    }
                }
                ::closedir(dir);
                for (const QByteArray &child : std::as_const(children)) {
                    if (::unlinkat(fd, child.constData(), 0) != 0) {
                        removeTree(fd, child.constData());
                    }
                }
            }
            ::close(fd);
        }
        ::unlinkat(parent, name, AT_REMOVEDIR);
    }

    QString m_root;
    QString m_path;
};
