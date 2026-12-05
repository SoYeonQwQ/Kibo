"""Offline contracts: no bot imports, screenshots, or real input events."""
import ast
import ctypes
import ctypes.wintypes as wt
from pathlib import Path
import types
import unittest

ROOT = Path(__file__).resolve().parents[1]

def definitions(bot, names, context):
    tree = ast.parse((ROOT / 'tools' / bot / (bot + '.py')).read_text(encoding='utf-8'))
    selected = [n for n in tree.body if isinstance(n, (ast.FunctionDef, ast.ClassDef)) and n.name in names]
    exec(compile(ast.Module(body=selected, type_ignores=[]), bot, 'exec'), context)
    return context

class BotContracts(unittest.TestCase):
    def test_native_input_size(self):
        for bot in ('release_bot', 'craft_bot'):
            with self.subTest(bot=bot):
                ctx = definitions(bot, {'KEYBDINPUT','MOUSEINPUT','HARDWAREINPUT','INPUTUNION','INPUT'}, {'ctypes':ctypes,'wt':wt})
                self.assertEqual(ctypes.sizeof(ctx['INPUT']),40 if ctypes.sizeof(ctypes.c_void_p)==8 else 28)

    def test_pid_selects_largest_visible_client_without_title(self):
        for bot in ('release_bot', 'craft_bot'):
            def enum(callback, _):
                for hwnd in (1,2,3): callback(hwnd,0)
            def pid(hwnd, ptr): ptr._obj.value=12 if hwnd!=3 else 99
            def rect(hwnd, ptr): ptr._obj.right,ptr._obj.bottom=(300,200) if hwnd==1 else (1920,1080); return True
            api=types.SimpleNamespace(EnumWindows=enum,GetWindowThreadProcessId=pid,
                IsWindowVisible=lambda h:True,GetWindowTextLengthW=lambda h:0,GetClientRect=rect)
            ctx=definitions(bot,{'find_window'},{'ctypes':ctypes,'wt':wt,'TARGET_PID':12,'WINDOW_TITLE':'AzurPromilia','user32':api})
            self.assertEqual(ctx['find_window'](),2)

    def test_release_requires_filters_and_final_confirmation(self):
        for missing in ('reset','t1','confirm_final'):
            calls=[]
            def click(name,*args):
                calls.append(name)
                if name==missing: raise RuntimeError('not recognized')
            def wait(name,*args): return ((1,2,3,4),1,(0,0,1920,1080))
            ctx=dict(START_DELAY=0,find_window=lambda:1,activate=lambda h:True,
                window_title=lambda h:'JP',user32=types.SimpleNamespace(GetForegroundWindow=lambda:1),
                click_title_bar=lambda h:None,log=lambda s:None,time=types.SimpleNamespace(sleep=lambda _:None),
                toggle_catch=lambda: calls.append('toggle'),wait_for=wait,click_box=lambda *a:None,
                wait_for_free=lambda *a:((1,2,3,4),(0,0,1920,1080)),click_template=click,
                click_fraction=lambda *a:None,TALENTS=['t1','t2'],DEBUG=False,
                pyautogui=types.SimpleNamespace(press=lambda *a:None))
            definitions('release_bot',{'run_once'},ctx)
            self.assertFalse(ctx['run_once'](True),missing)
            self.assertEqual(calls.count('toggle'),2,'restore auto-log toggle on every outcome')

    def test_release_enters_mode_before_waiting_for_selection(self):
        calls=[]
        def selected(*args):
            self.assertIn('confirm_quick',calls,'selection must precede enabled confirm')
            return None,None
        ctx=dict(START_DELAY=0,find_window=lambda:1,activate=lambda h:True,window_title=lambda h:'JP',
            user32=types.SimpleNamespace(GetForegroundWindow=lambda:1),log=lambda s:None,
            time=types.SimpleNamespace(sleep=lambda _:None),
            wait_for=lambda *a:((1,2,3,4),1,(0,0,1920,1080)),click_box=lambda *a:None,
            wait_for_free=selected,click_template=lambda name,*a:calls.append(name),TALENTS=['t1','t2'],DEBUG=False)
        definitions('release_bot',{'run_once'},ctx)
        self.assertFalse(ctx['run_once']())
        self.assertIn('quickselect',calls)

if __name__=='__main__': unittest.main()
