"""One default Lighter home. Only same-format, same-rootfs replacements."""
import fcntl, hashlib, json, os, plistlib, re, shutil, subprocess as sp, sys, tempfile, time
from pathlib import Path as P

home=P.home()
vm=home/'.lighter'
prefix=home/'.local'
binpath=prefix/'bin'
store=prefix/'share/flint'
active=store/'active.json'
pending=store/'pending.json'
agent=home/'Library/LaunchAgents/dev.lighter.machine.plist'
config=vm/'config.json'
disk=vm/'data.img'
pidfile=vm/'lighter.pid'
ctx=['docker','--context','lighter']
endpoint='unix://'+str(vm/'docker.sock')
files=[agent,config,vm/'previous-context']
pins=dict(x.split('=',1) for x in P('versions.env').read_text().splitlines() if '=' in x)

def require(cond,msg):
    if not cond: raise RuntimeError(msg)

def output(*args):
    return sp.check_output(args,text=True,timeout=60).strip()

def run(*args):
    sp.run(args,check=True,timeout=180)

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1048576),b''): h.update(chunk)
    return h.hexdigest()

def uuid(path):
    return re.search(r'uuid ([-A-Fa-f0-9]+)',output('otool','-l',path))[1]

def process():
    if not pidfile.exists(): return ''
    pid=pidfile.read_text().strip()
    require(pid.isdigit(),'Invalid PID file')
    p=sp.run(['ps','-p',pid,'-o','command='],capture_output=True,text=True)
    return p.stdout.strip()

def settings():
    return json.loads(config.read_text()) if config.exists() else {}

def compatible():
    cfg=settings()
    require(not disk.exists() or cfg.get('format')==1,'Unknown disk format. Keep the disk offline and inspect config.json.')
    require(not cfg or cfg.get('format')==1,'Unsupported configuration')
    require(not any(cfg.get(k) for k in ('lan','direct','usb')),'Disable LAN/direct mode or automatic USB attachment before migration.')
    require(not (home/'.flint-display/stop').exists(),'Stop the display with flint stop first.')

def pair(exe):
    base=exe.parent.parent
    guest=base/'share/lighter'
    if not (guest/'Image').exists(): guest=base.parent/'guest/out'
    require(output(exe,'--version')=='lighter '+pins['LIGHTER_VERSION'],'Unqualified existing Lighter version')
    require((guest/'Image').is_file() and (guest/'kernel.version').read_text().strip()==pins['KERNEL_VERSION'],'Unqualified kernel')
    require(digest(guest/'rootfs.ext4')==pins['ROOTFS_SHA'],'Unqualified root filesystem')
    return guest

def inventory():
    return [set(output(*ctx,*cmd.split()).splitlines()) for cmd in
            ('ps -aq --no-trunc','image ls -aq --no-trunc','volume ls -q','network ls -q --no-trunc')]

def identity():
    return (disk.stat().st_ino,disk.stat().st_size) if disk.exists() else None

def save(path,data):
    tmp=path.with_suffix('.tmp')
    tmp.write_text(json.dumps(data,indent=2))
    tmp.replace(path)

def stop(exe):
    if process(): run(exe,'stop')
    if agent.exists(): run(exe,'uninstall')
    for _ in range(100):
        if not process(): return
        time.sleep(.2)
    raise RuntimeError('VM still running. No forced shutdown.')

def link(path,target):
    tmp=path.with_name('.'+path.name+'.flint-new')
    tmp.symlink_to(target)
    tmp.replace(path)

def restore(info,was_running):
    folder=P(info['folder'])
    compatible()
    if info['disk']:
        require(tuple(info['disk'])==identity(),'Disk identity changed. Inspect offline before any restart.')
    old=info['old']
    if old:
        require(digest(P(old))==info['hash'],'Original executable changed. Inspect saved pair under '+str(folder))
        guest=pair(P(old))
        require(digest(guest/'Image')==info['image'],'Original kernel changed. Inspect saved pair.')
    for name,value in info['links'].items():
        target=binpath/name
        if target.is_symlink() and target.resolve().is_relative_to(store.resolve()): target.unlink()
        if value and not target.is_symlink(): link(target,value)
    for path in files:
        src=folder/path.name
        if src.exists(): shutil.copy2(src,path)
        elif path!=config: path.unlink(missing_ok=True)
    if old and was_running:
        if agent.exists(): run('launchctl','bootstrap','gui/'+str(os.getuid()),agent)
        else: run(old,'start')
        wait_ready()
    if info.get('prior'): save(active,info['prior'])
    else: active.unlink(missing_ok=True)
    pending.unlink(missing_ok=True)

def resources():
    cpus=int(output('sysctl','-n','hw.logicalcpu'))
    ram=int(output('sysctl','-n','hw.memsize'))//2**30
    def ask(name,default,limit):
        n=int(input(f'{name} [{default}] ') or default)
        require(0<n<=limit,'Resource outside allowed range')
        return str(n)
    return ['--cpus',ask('vCPUs',min(8,cpus),cpus),'--memory',str(1024*int(ask('RAM GiB',min(12,ram//2),ram-1))),
            '--disk',ask('Disk GiB',64,65536),'--publish','localhost']

def wait_ready():
    for _ in range(90):
        if sp.call(['docker','-H',endpoint,'info'],stdout=sp.DEVNULL,stderr=sp.DEVNULL,timeout=10)==0: break
        time.sleep(1)
    else: raise RuntimeError('Docker failed to start')

def verify(new,before,original,selection):
    run(new,'install')
    pl=plistlib.loads(agent.read_bytes())
    app=vm/'lighter.app/Contents/MacOS/lighter'
    require(pl['ProgramArguments']==[str(app),'run'] and P(pl['EnvironmentVariables']['LIGHTER_GUEST_DIR']).resolve()==new.parent.parent/'share/lighter','Incorrect login service')
    wait_ready()
    # RunAtLoad already started the VM. Lighter rejects a second start.
    if 'lighter' not in output('docker','context','ls','--format','{{.Name}}').splitlines():
        run('docker','context','create','lighter','--description','lighter','--docker','host='+endpoint)
    require(process()==str(app)+' run' and uuid(app)==uuid(new),'Wrong running bundle')
    require(P(shutil.which('lighter')).resolve()==new,'PATH mismatch')
    require(output('docker','context','inspect','lighter','--format','{{.Endpoints.docker.Host}}')==endpoint,'Unexpected Docker endpoint')
    require(all(settings().get(k)==v for k,v in original.items() if k!='gpu'),'Configuration drift')
    require(all(a<=b for a,b in zip(before,inventory())),'Docker inventory changed')
    print('Running',process(),uuid(app))
    run('codesign','--verify','--strict',app)
    require(settings().get('gpu'),'GPU is disabled')
    run(new,'config')
    run(*ctx,'load','-i',P(os.environ['BUILD'])/'smoke.tar')
    run('tests/smoke')
    require('Flint ICD static KosmicKrisp' in (vm/'machine.log').read_text(errors='replace'),'Missing static backend marker')
    if selection!='lighter': run('docker','context','use',selection)

def main(action):
    require(action in ('install','uninstall','plan'),'Unexpected action')
    require(os.getuid()!=0,'Run without sudo')
    for var in ['LIGHTER_HOME','LIGHTER_GUEST_DIR','DOCKER_HOST','DOCKER_CONTEXT']:
        require(var not in os.environ,'Unset '+var+' before switching')
    old=shutil.which('lighter')
    old=P(old).resolve() if old else None
    prior=json.loads(active.read_text()) if active.exists() else None
    selection=output('docker','context','show')
    running=process()
    print('Current CLI',old,'\nVM',running or 'stopped','\nLogin agent',agent if agent.exists() else 'none')
    print('Data',disk,identity(),'\nResources',{k:settings().get(k) for k in ('format','cpus','memory_mib','disk_gib','gpu')})
    print('Docker context',selection,'\nDestination',binpath,'and',store)
    print('Same home and disk. Graceful shutdown interrupts containers. Login registration changes. No bridged LAN.')
    require(not pending.exists(),'Incomplete transaction. Inspect '+str(pending)+' before recovery.')
    compatible()
    require(not any(agent.parent.glob('*brew*lighter*.plist')),'Stop and unregister alternate brew service first.')
    require(not (disk.exists() or running or agent.exists()) or old,'Existing state without matching CLI')
    require(not any(p.is_symlink() for p in [*files,vm,disk,store]),'Symlinked state needs manual inspection')
    if agent.exists():
        pl=plistlib.loads(agent.read_bytes())
        require(pl.get('Label')=='dev.lighter.machine' and pl.get('ProgramArguments',[])[1:]==['run'],'Unexpected launch agent')
    require(not running or old and running.endswith('/lighter run'),'Unexpected machine process')
    if not running and (vm/'docker.sock').exists():
        require(sp.call(['docker','-H',endpoint,'info'],stdout=sp.DEVNULL,stderr=sp.DEVNULL,timeout=10)!=0,'Unidentified live VM')
    if prior: require(old==P(prior['new']),'Flint is shadowed on PATH')
    if old:
        guest=pair(old)
        if agent.exists():
            configured=P(pl['ProgramArguments'][0]).resolve()
            require(configured in [old,(guest/'lighter.app/Contents/MacOS/lighter').resolve(),vm/'lighter.app/Contents/MacOS/lighter'],'Foreign login executable')
        if running:
            app=P(running[:-4]).resolve()
            require(app in [(guest/'lighter.app/Contents/MacOS/lighter').resolve(),vm/'lighter.app/Contents/MacOS/lighter',old],'Unexpected VM location')
            if app.parent.name=='MacOS' and app.is_relative_to(vm):
                require(uuid(app)==uuid(old),'Stale VM bundle')
    if 'lighter' in output('docker','context','ls','--format','{{.Name}}').splitlines():
        require(output('docker','context','inspect','lighter','--format','{{.Endpoints.docker.Host}}')==endpoint,'Foreign context named lighter')
    before=inventory() if running else []
    print('Containers, images, volumes, networks',list(map(len,before)))
    if action=='plan': return
    require(sp.call(['launchctl','print','gui/'+str(os.getuid())],stdout=sp.DEVNULL)==0,'Use a logged-in GUI Terminal')
    require(str(binpath) in os.get_exec_path(),'Prepend ~/.local/bin to PATH first')
    require(not old or shutil.which('lighter')==str(binpath/'lighter') or os.get_exec_path().index(str(binpath))<os.get_exec_path().index(str(P(shutil.which('lighter')).parent)),'Prepend ~/.local/bin')
    links={}
    for name in ['lighter','flint']:
        path=binpath/name
        require(not path.exists() or path.is_symlink() and (prior or name=='lighter'),'Unmanaged '+str(path))
        if prior: require(path.resolve()==P(prior['new']).with_name(name),'Changed symlink')
        links[name]=os.readlink(path) if path.is_symlink() else None
    original=settings()
    if action=='uninstall':
        require(prior,'No active Flint installation')
        if prior['old']:
            previous=P(prior['old'])
            require(previous.is_file() and digest(previous)==prior['hash'] and digest(pair(previous)/'Image')==prior['image'],'Previous runtime changed. Inspect saved pair first.')
        require(not prior['disk'] or tuple(prior['disk'])==identity(),'Disk changed. Inspect offline before restoring.')
        saved=P(prior['folder'])/'config.json'
        if saved.exists():
            require(json.loads(saved.read_text()).get('disk_gib')==original.get('disk_gib'),'Disk configuration changed. Do not shrink it.')
        print('Restore previous runtime',prior['old'],'and saved configuration from',prior['folder'])
    else:
        build=P(os.environ['BUILD'])
        src=build/'release'
        pair(src/'bin/lighter')
        print('New release UUID',uuid(src/'bin/lighter'))
        args=resources() if not original else []
    require(input('Type '+action+' to approve downtime and switch: ')==action,'Cancelled')
    require(process()==running and settings()==original,'State changed while awaiting approval')
    binpath.mkdir(parents=True,exist_ok=True)
    store.mkdir(parents=True,exist_ok=True)
    lock=(store/'lock').open('a')
    fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
    require(not pending.exists() and (json.loads(active.read_text()) if active.exists() else None)==prior,'Transaction conflict')
    try:
        if action=='uninstall':
            save(pending,prior)
            stop(old)
            restore(prior,prior['running'])
            return
        folder=P(tempfile.mkdtemp(dir=store))
        for path in files:
            if path.exists(): shutil.copy2(path,folder/path.name)
        if old:
            (folder/'previous/bin').mkdir(parents=True)
            shutil.copy2(old,folder/'previous/bin/lighter')
            shutil.copytree(guest,folder/'previous/share/lighter',symlinks=True)
        shutil.copytree(src,folder/'release')
        sp.run(['shasum','-a256','-c','SHA256SUMS'],cwd=folder/'release',check=True,stdout=sp.DEVNULL)
        new=folder/'release/bin/lighter'
        info=dict(folder=str(folder),new=str(new),prior=prior,links=links,running=bool(running),
                  old=str(old) if old else None,disk=identity(),hash=digest(old) if old else None,
                  image=digest(guest/'Image') if old else None)
        require(process()==running and settings()==original,'State changed while staging. Retry after inspecting the runtime.')
        require(not old or P(shutil.which('lighter')).resolve()==old,'CLI changed during backup')
        save(pending,info)
        if old: stop(old)
        try:
            for name in links: link(binpath/name,new.with_name(name))
            if args or not original.get('gpu'): run(new,'config',*args,'--gpu','on')
            verify(new,before,original,selection)
            remembered=folder/'previous-context'
            if remembered.exists(): shutil.copy2(remembered,vm/'previous-context')
            require(not info['disk'] or identity()==info['disk'],'Unexpected disk change')
            save(active,info)
            print('Verified. Rollback files',folder)
            pending.unlink()
        except BaseException:
            stop(new)
            restore(info,bool(running))
            raise
    finally:
        if output('docker','context','show')!=selection: run('docker','context','use',selection)

if __name__=='__main__':
    os.umask(0o077)
    try: main(sys.argv[1])
    except Exception as e: sys.exit(str(e)+('\nInspect '+str(pending)+' before restarting.' if pending.exists() else ''))
