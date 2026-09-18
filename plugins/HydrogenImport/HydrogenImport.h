#ifndef _HYDROGEN_IMPORT_H
#define _HYDROGEN_IMPORT_H

#include <QString>

#include "ImportFilter.h"

namespace HexStudio
{


class HydrogenImport : public ImportFilter
{
public:
	HydrogenImport( const QString & _file );
        bool readSong();

	~HydrogenImport() override = default;

	gui::PluginView* instantiateView( QWidget * ) override
	{
		return( nullptr );
	}
private:
	bool tryImport( TrackContainer* tc ) override;
};


} // namespace HexStudio

#endif

