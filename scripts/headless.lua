-- Headless console listener for Blumix test ROMs.
-- Captures bytes written to the Nocash console register ($21FC), prints each
-- completed line, and stops the test runner once a line has been received or
-- after a bounded number of frames.

local CONSOLE_REGISTER = 0x21FC
local MAX_FRAMES = 120

local line = {}
local completedLines = 0
local stopRequested = false
local frameCount = 0
local stopped = false

local function flushLine()
	local text = table.concat(line)

	line = {}
	text = text:gsub("\r$", "")
	if #text > 0 then
		print(text)
	end
end

local function stop(exitCode)
	if stopped then
		return
	end
	stopped = true
	emu.stop(exitCode)
end

local function onConsoleWrite(address, value)
	if type(value) ~= "number" then
		return
	end

	value = value % 256
	if value == 0 then
		return
	end

	if value == 10 then
		flushLine()
		completedLines = completedLines + 1
		stopRequested = true
	else
		line[#line + 1] = string.char(value)
	end
end

local function onEndFrame()
	frameCount = frameCount + 1

	if stopRequested then
		flushLine()
		stop(0)
		return
	end

	if frameCount >= MAX_FRAMES then
		flushLine()
		print("BLUMIX HEADLESS FAILED: no complete console line received")
		stop(1)
	end
end

emu.addMemoryCallback(onConsoleWrite, emu.callbackType.write, CONSOLE_REGISTER, CONSOLE_REGISTER,
	emu.cpuType.snes, emu.memType.snesMemory)
emu.addEventCallback(onEndFrame, emu.eventType.endFrame)
