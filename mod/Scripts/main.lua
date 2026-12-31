-- ThresholdCrawl v0.3.1 test release, Steam build 27748096.
-- Startup only. Do not hot-reload while a player is transitioning.
local directory = debug.getinfo(1, 'S').source:gsub('^@', ''):gsub('[^/\\]+$', '')
local apply, message = package.loadlib(directory .. 'ThresholdCrawlNative.dll', 'Apply')
if not apply then error('[ThresholdCrawl] Could not load helper: ' .. tostring(message)) end
apply()
local file = io.open(directory .. 'ThresholdCrawl-native.log', 'r')
local status = file and file:read('*a') or ''
if file then file:close() end
if not status:find('SUCCESS: ThresholdCrawl v0.3.1 patches verified and applied.', 1, true) then
    error('[ThresholdCrawl] Disabled: build/byte verification failed. See ThresholdCrawl-native.log.')
end
print('[ThresholdCrawl] v0.3.1 test release: input-driven crawl steering, uninterrupted local crawl cycle, steady prone view, and owner-only duplicate-hand suppression. Speed remains 72/52. Install matching versions on host and clients.\n')
local report = package.loadlib(directory .. 'ThresholdCrawlNative.dll', 'WriteStatus')
if report and type(LoopInGameThreadWithDelay) == 'function' then
    local timer = LoopInGameThreadWithDelay(2000, function() report() end)
end
