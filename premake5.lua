PROJECT_GENERATOR_VERSION = 3

include("./garrysmod_common/")
CreateWorkspace({name = "nothingissacred", abi_compatible = false, path = "projects/"})
	CreateProject({serverside = true, source_path = "src", manual_files = false})
		IncludeHelpersExtended()
		IncludeDetouring()
		IncludeScanning()

		files({
			"src/**.*"
		})
