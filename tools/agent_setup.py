import os,sys,subprocess,shutil,pathlib,datetime
ROOT=pathlib.Path(__file__).resolve().parents[1]
LOG=ROOT/'logs'/'autonomous_setup.log'
LOG.parent.mkdir(parents=True,exist_ok=True)
def log(s):
    print(s,flush=True)
    with LOG.open('a',encoding='utf-8') as f:f.write(s+'\n')
def find(name):
    return shutil.which(name)
def run(cmd,timeout=900):
    log('RUN: '+' '.join(cmd))
    try:
        with LOG.open('a',encoding='utf-8') as f:
            p=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout,check=False)
        log('EXIT CODE: '+str(p.returncode))
        return p.returncode==0
    except Exception as e:
        log('ERROR: '+repr(e));return False
def refresh_path():
    dirs=[os.path.join(os.environ.get('ProgramFiles','C:\\Program Files'),'Git','cmd'),os.path.join(os.environ.get('ProgramFiles','C:\\Program Files'),'nodejs'),os.path.join(os.environ.get('APPDATA',''),'npm')]
    os.environ['PATH']=os.pathsep.join(dirs+[os.environ.get('PATH','')])
def main():
    LOG.write_text('=== Setup started '+datetime.datetime.now().isoformat()+' ===\n',encoding='utf-8')
    log('Python: '+sys.version.split()[0]);refresh_path()
    log('Git: '+str(find('git')));log('npm: '+str(find('npm.cmd')));log('Codex: '+str(find('codex.cmd') or find('codex.exe')))
    missing=[name for name,exe in [('Git','git'),('Node','npm.cmd'),('Codex','codex.cmd')] if not find(exe) and not (name=='Codex' and find('codex.exe'))]
    if not missing:log('SUCCESS: All tools found. Codex login may still be required.');return 0
    log('Missing: '+', '.join(missing))
    winget=find('winget.exe') or find('winget')
    log('winget: '+str(winget))
    if not winget:log('ERROR: winget unavailable. Install App Installer from Microsoft Store.');return 2
    if 'Git' in missing:
        log('Installing Git for Windows (this may prompt for UAC)...')
        if not run([winget,'install','--id','Git.Git','--exact','--source','winget','--accept-source-agreements','--accept-package-agreements','--disable-interactivity']):return 3
        refresh_path()
        if not find('git'):log('ERROR: Git installed but not visible; restart launcher.');return 3
    if 'Node' in missing:
        log('Installing Node.js LTS (this may prompt for UAC)...')
        if not run([winget,'install','--id','OpenJS.NodeJS.LTS','--exact','--source','winget','--accept-source-agreements','--accept-package-agreements','--disable-interactivity']):return 4
        refresh_path()
        if not find('npm.cmd'):log('ERROR: npm not visible; restart launcher.');return 4
    if 'Codex' in missing:
        npm=find('npm.cmd')
        if not npm:log('ERROR: npm unavailable.');return 5
        log('Installing official Codex CLI...')
        if not run([npm,'install','--global','@openai/codex','--ignore-scripts','--no-audit','--no-fund']):return 5
        refresh_path()
        if not (find('codex.cmd') or find('codex.exe')):log('ERROR: Codex not visible; restart launcher.');return 5
    log('SUCCESS: prerequisites installed. Sign in to Codex if prompted when starting agent.');return 0
if __name__=='__main__':
    try:sys.exit(main())
    except Exception as e:log('UNHANDLED ERROR: '+repr(e));sys.exit(10)
