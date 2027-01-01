"""Offline routing test for the two independent Windows launchers."""
from pathlib import Path
from unittest.mock import patch, Mock
import installer as i
root=Path('fixture-vise')
def run(menu,inputs):
    install=Mock();export=Mock();choose=Mock(return_value=Path('fixture/audio.rpf'));remember=Mock()
    with patch('builtins.input',side_effect=inputs),patch.object(i.core,'detected_root',return_value=root),patch.object(i.archive_paths,'detect',return_value=None),patch.object(i.archive_paths,'choose',choose),patch.object(i.archive_paths,'remember',remember),patch.object(i,'closed'),patch.object(i,'install',install),patch.object(i,'export_manual',export):
        menu()
    return install,export,choose,remember
a,b,c,d=run(i.main,['1','2','y','0'])
a.assert_called_once_with(root,5);b.assert_not_called()
a,b,c,d=run(i.main,['4','0'])
a.assert_not_called();b.assert_not_called();c.assert_called_once_with(root,i.HERE.parent,force=True);d.assert_called_once()
a,b,c,d=run(i.manual_main,['1','3','y','0'])
a.assert_not_called();b.assert_called_once_with(root,8)
a,b,c,d=run(i.manual_main,['3','0'])
a.assert_not_called();b.assert_not_called();c.assert_called_once_with(root,i.HERE.parent,force=True);d.assert_called_once()
bat=(i.HERE.parent/'Instalacao_Manual.bat').read_text()
assert 'call "%~dp0Instalar.bat" --manual' in bat
print('PASS separate automatic and manual menus, archive path options and manual launcher dispatch.')
