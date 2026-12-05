local fileName = "main.flt"
local execName = "main"

local fltcc = {
	args = {
		fileName,
		"-o",
		execName,
		"-c",
	},
	conf = {
		min_ver = "0.0.0",
		message = "Currently running FLTCC v" .. FLTCC_VERSION,
		quiet = false,
	},
}

return fltcc
