/*
 * RuntimeLog.cpp - Runtime behavior logger
 *
 * This file is part of HexStudio - https://HexStudio.io
 */

#include "RuntimeLog.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfoList>
#include <QMutex>
#include <QMutexLocker>
#include <QStringList>
#include <QStandardPaths>
#include <QTextStream>

#include <cstdlib>

namespace HexStudio
{

namespace
{

constexpr qint64 RetentionMs = 7LL * 24LL * 60LL * 60LL * 1000LL;

QMutex s_mutex;
QFile* s_logFile = nullptr;
bool s_shutdown = false;
QString s_logDirectory;

QString timestamp()
{
	return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
}

QStringList appLogDirectories()
{
	QStringList directories;

	const QString appDir = QCoreApplication::applicationDirPath();
	if (!appDir.isEmpty())
	{
		const QString installedLogDir = QDir(appDir).filePath(QStringLiteral("log"));
		if (QDir(installedLogDir).exists())
		{
			directories << installedLogDir;
		}
	}

	const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
	if (!dataDir.isEmpty())
	{
		directories << QDir(dataDir).filePath(QStringLiteral("HexStudio/log"));
	}

	if (!appDir.isEmpty())
	{
		directories << QDir(appDir).filePath(QStringLiteral("log"));
	}

	directories << QDir::current().filePath(QStringLiteral("log"));
	directories.removeDuplicates();
	return directories;
}

QString appLogDirectory()
{
	if (!s_logDirectory.isEmpty())
	{
		return s_logDirectory;
	}

	const auto directories = appLogDirectories();
	return directories.isEmpty() ? QString() : directories.first();
}

void cleanupOldLogs(QDir& logDir)
{
	const auto now = QDateTime::currentDateTime();
	const auto files = logDir.entryInfoList(QStringList{QStringLiteral("*.log")}, QDir::Files | QDir::NoSymLinks);
	for (const auto& file : files)
	{
		if (file.lastModified().msecsTo(now) > RetentionMs)
		{
			QFile::remove(file.absoluteFilePath());
		}
	}
}

void ensureOpenLocked()
{
	if (s_logFile || s_shutdown)
	{
		return;
	}

	for (const QString& logPath : appLogDirectories())
	{
		QDir logDir(logPath);
		if (!logDir.exists() && !QDir().mkpath(logPath))
		{
			continue;
		}

		cleanupOldLogs(logDir);

		const QString fileName = QStringLiteral("HexStudio_%1.log")
			.arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz")));

		auto file = new QFile(logDir.filePath(fileName));
		if (!file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
		{
			delete file;
			continue;
		}

		s_logDirectory = logPath;
		s_logFile = file;
		return;
	}
}

void writeLocked(const QString& level, const QString& event, const QString& detail)
{
	ensureOpenLocked();
	if (!s_logFile)
	{
		return;
	}

	QTextStream out(s_logFile);
	out << '[' << timestamp() << "] [" << level << "] " << event;
	if (!detail.isEmpty())
	{
		out << " | " << detail;
	}
	out << Qt::endl;
	s_logFile->flush();
}

QString qtMessageLevel(QtMsgType type)
{
	switch (type)
	{
		case QtDebugMsg:
			return QStringLiteral("DEBUG");
		case QtInfoMsg:
			return QStringLiteral("INFO");
		case QtWarningMsg:
			return QStringLiteral("WARNING");
		case QtCriticalMsg:
			return QStringLiteral("ERROR");
		case QtFatalMsg:
			return QStringLiteral("FATAL");
	}

	return QStringLiteral("INFO");
}

QString messageContext(const QMessageLogContext& context, const QString& msg)
{
	QString detail = msg;
	if (context.file)
	{
		detail += QStringLiteral(" (%1:%2").arg(QString::fromLocal8Bit(context.file)).arg(context.line);
		if (context.function)
		{
			detail += QStringLiteral(", %1").arg(QString::fromLocal8Bit(context.function));
		}
		detail += QLatin1Char(')');
	}

	return detail;
}

void write(const QString& level, const QString& event, const QString& detail)
{
	QMutexLocker locker(&s_mutex);
	writeLocked(level, event, detail);
}

} // namespace

void RuntimeLog::init()
{
	QMutexLocker locker(&s_mutex);
	writeLocked(QStringLiteral("INFO"), QStringLiteral("LOG_CREATED"), appLogDirectory());
}

void RuntimeLog::shutdown()
{
	QMutexLocker locker(&s_mutex);
	if (s_logFile)
	{
		writeLocked(QStringLiteral("INFO"), QStringLiteral("LOG_CLOSED"), {});
		s_logFile->close();
		delete s_logFile;
		s_logFile = nullptr;
	}
	s_shutdown = true;
}

void RuntimeLog::debug(const QString& event, const QString& detail)
{
	write(QStringLiteral("DEBUG"), event, detail);
}

void RuntimeLog::info(const QString& event, const QString& detail)
{
	write(QStringLiteral("INFO"), event, detail);
}

void RuntimeLog::warning(const QString& event, const QString& detail)
{
	write(QStringLiteral("WARNING"), event, detail);
}

void RuntimeLog::error(const QString& event, const QString& detail)
{
	write(QStringLiteral("ERROR"), event, detail);
}

void RuntimeLog::pageOpened(const QString& page)
{
	info(QStringLiteral("PAGE_OPEN"), page);
}

void RuntimeLog::pageClosed(const QString& page)
{
	info(QStringLiteral("PAGE_CLOSE"), page);
}

void RuntimeLog::qtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
	write(qtMessageLevel(type), QStringLiteral("QT_MESSAGE"), messageContext(context, msg));

	if (type == QtFatalMsg)
	{
		std::abort();
	}
}

} // namespace HexStudio
