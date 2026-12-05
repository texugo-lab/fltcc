bldit_version = "1.2.0"
package_version = "0.0.0"

dependencies = {}

targets = {
	default = {
		build = function()
			return os.execute("make")
		end,
		install = function()
			return os.execute("make install")
		end,
		uninstall = function()
			return os.execute("make uninstall")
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
