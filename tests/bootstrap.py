"""Exercise the shipped Lua bootstrap without loading UE4SS or the game."""
from pathlib import Path
import sys

from lupa.lua54 import LuaRuntime,LuaError
source=(Path(__file__).resolve().parents[1]/'mod/Scripts/main.lua').read_text(encoding='utf-8')
fixture='''
logs={}; timers={}; applied=0; reports=0
print=function(s) logs[#logs+1]=s end
package.loadlib=function(path,symbol)
 if fail_load then return nil,"fixture load failure" end
 if symbol=="Apply" then return function() applied=applied+1 end end
 if symbol=="WriteStatus" then return function() reports=reports+1 end end
end
io.open=function(path,mode)
 if missing_log then return nil end
 return {read=function() return status_marker end, close=function() end}
end
LoopInGameThreadWithDelay=function(delay,fn) timers[#timers+1]={delay=delay,fn=fn}; return #timers end
'''
def run(marker='SUCCESS: ThresholdCrawl v0.3.1 patches verified and applied.',**opts):
 lua=LuaRuntime();lua.execute(fixture);lua.globals().status_marker=marker
 for k,v in opts.items():lua.globals()[k]=v
 try:lua.execute(source,name='@Scripts/main.lua');return lua,None
 except LuaError as e:return lua,str(e)
lua,error=run();assert error is None and lua.globals().applied==1
assert len(lua.globals().timers)==1 and lua.globals().timers[1]['delay']==2000
lua.globals().timers[1]['fn']();assert lua.globals().reports==1
for options in ({'fail_load':True},{'missing_log':True}):
 lua,error=run(**options);assert error and len(lua.globals().timers)==0
lua,error=run(marker='REFUSED: unsupported build');assert error and len(lua.globals().timers)==0

for old in ['0.2','0.3']:
 lua,error=run(marker='SUCCESS: ThresholdCrawl v'+old+' patches verified and applied.');assert error
print('PASS Lua 5.4: startup, matching v0.3.1 marker, status timer, missing helper/log refusal, unknown-build and old-version marker refusal. No game loaded.')
