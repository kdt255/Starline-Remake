#include <src/app/application.hpp>

auto WINAPI wWinMain ( HINSTANCE instance, HINSTANCE, PWSTR, int ) -> int
{
	const auto com_ready = SUCCEEDED ( CoInitializeEx ( nullptr, COINIT_APARTMENTTHREADED ) );
	const auto started = com_ready && application->setup ( instance );
	const auto finished = started && application->run ( );

	application->shutdown ( );

	if ( com_ready )
	{
		CoUninitialize ( );
	}

	if ( !started )
	{
		MessageBoxW ( nullptr, L"Failed to start. Make sure the fonts folder is next to the executable.", L"Starline-Remake", MB_ICONERROR | MB_OK );
	}

	return finished ? 0 : 1;
}
