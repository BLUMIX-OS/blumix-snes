-- Forward PVSnesLib consoleNocashMessage writes ($21FC) to stdout.
local message = {}
local previousWasCR = false

local function flushMessage()
    print(table.concat(message))
    message = {}
end

emu.addMemoryCallback(function(_, value)
    if value == 13 then
        flushMessage()
        previousWasCR = true
    elseif value == 10 then
        if not previousWasCR then
            flushMessage()
        end
        previousWasCR = false
    else
        previousWasCR = false
        message[#message + 1] = string.char(value)
    end
end, emu.callbackType.write, 0x21FC, 0x21FC, emu.cpuType.snes, emu.memType.snesMemory)
