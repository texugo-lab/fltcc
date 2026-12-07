bldit_version = "1.2.0"
package_version = "0.0.0"

dependencies = {}

targets = {
	default = {
		build = function()
			return os.execute("make")
		end,
		install = function()
			return os.execute("make install PREFIX=~/.local")
		end,
		uninstall = function()
			return os.execute("make uninstall PREFIX=~/.local")
		end,
	},
	quiet = {
		build = function()
			return os.execute("make &>/tmp/pkgit_build.log")
		end,
		install = function()
			return os.execute("make install &>/tmp/pkgit_build.log")
		end,
		uninstall = function()
			return os.execute("make uninstall &>/tmp/pkgit_build.log")
		end,
	},
}
