/*
 * RuntimeLog.h - Runtime behavior logger
 *
 * This file is part of HexStudio - https://HexStudio.io
 */

#ifndef LMMS_RUNTIME_LOG_H
#define LMMS_RUNTIME_LOG_H

#include <QString>
#include <QtGlobal>

#include "lmms_export.h"

struct QMessageLogContext;

namespace HexStudio
{

class LMMS_EXPORT RuntimeLog
{
public:
	static void init();
	static void shutdown();

	static void debug(const QString& event, const QString& detail = {});
	static void info(const QString& event, const QString& detail = {});
	static void warning(const QString& event, const QString& detail = {});
	static void error(const QString& event, const QString& detail = {});

	static void pageOpened(const QString& page);
	static void pageClosed(const QString& page);

	static void qtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg);
};

} // namespace HexStudio

#endif // LMMS_RUNTIME_LOG_H
