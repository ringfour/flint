"""Filesystem rollback under a disposable HOME without CLI or launchd calls."""
import importlib.util, json, os, tempfile, unittest
from pathlib import Path
from unittest.mock import patch

class Switch(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        spec=importlib.util.spec_from_file_location('switch','scripts/switch.py')
        self.m=m=importlib.util.module_from_spec(spec)
        with patch.dict(os.environ, HOME=tmp.name):
            spec.loader.exec_module(m)
        for directory in (m.vm,m.binpath,m.store,m.agent.parent): directory.mkdir(parents=True,exist_ok=True)
        self.folder=m.store/'example'
        self.folder.mkdir()
        (self.folder/'config.json').write_text('{"format":1,"gpu":false}')
        m.config.write_text('{"format":1,"gpu":true}')
        m.disk.write_bytes(b'preserve me')
        m.pending.touch()
        m.active.touch()
        for name in ['lighter','flint']: m.link(m.binpath/name,self.folder/name)
        self.info=dict(folder=str(self.folder),disk=m.identity(),old=None,links={'lighter':'../original','flint':None})

    def test_restore(self):
        m=self.m
        m.restore(self.info,False)
        self.assertEqual(os.readlink(m.binpath/'lighter'),'../original')
        self.assertFalse((m.binpath/'flint').is_symlink())
        self.assertFalse(m.pending.exists() or m.active.exists() or m.settings()['gpu'])
        self.assertEqual(m.disk.read_bytes(),b'preserve me')

    def test_refuse_new_format(self):
        self.m.config.write_text('{"format":2}')
        with self.assertRaises(RuntimeError): self.m.restore(self.info,False)
        self.assertTrue(self.m.pending.exists())

    def test_refuse_changed_disk(self):
        self.m.disk.write_bytes(b'changed')
        with self.assertRaises(RuntimeError): self.m.restore(self.info,False)
        self.assertTrue(self.m.active.exists())

if __name__=='__main__': unittest.main()
