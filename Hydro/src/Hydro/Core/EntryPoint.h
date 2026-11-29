#pragma once
#include "Hydro/Core/Application.h"

extern Hydro::Application* Hydro::CreateApplication(const Hydro::ApplicationCommandLine& commandLine);

int main(int argc, char** argv)
{
	Hydro::ApplicationCommandLine commandLine;
	for (int i = 1; i < argc; i++)
	{
		commandLine.Arguments.emplace_back(argv[i]);
	}

	Hydro::Application* app = Hydro::CreateApplication(commandLine);

	app->Init();
	app->Run();
	app->Shutdown();

	const int exitCode = app->GetExitCode();
	delete app;
	return exitCode;
}
