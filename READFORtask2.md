After executing the playbook.yml (If you don't already have a local gitea user set up with it. Because of the way it is set up, you can't use the browser to register a new user)
```bash
sudo -u git env GITEA_WORK_DIR=/var/lib/gitea /usr/local/bin/gitea --config /etc/gitea/app.ini admin user create --admin --username <your_username> --password <your_password> --email <your_email@example.com>
```

## Git/Gtea Setup
This is how I got started, setting up a local repo in debian with an `upstream` repo, `backup` repo, and my gitea repo as my `origin` repo. But you can also get started by cloning from https://github.com/Ian-Milin845/LibreSprite-Backup-Shared.git
```bash
git clone --recursive https://github.com/LibreSprite/LibreSprite

# 1. I moved my local test fixes off master onto a feature branch
git checkout -b fix/headless-tests

# 2. Stage all modified files
git add -A
git commit -m "Fix headless unit test linking and filter broken upstream test targets"

# 3. Preserve upstream and add shared private backup remote
git remote rename origin upstream
git remote add backup https://github.com/Ian-Milin845/LibreSprite-Backup-Shared.git

# 4. Push both original, unaltered master and feature branch to the shared backup
# (We will never push more commit changes to master in Ian-Milin845/LibreSprite-Backup-Shared.git 
# That repo is only for sharing other branches)
git push -u backup master
git push -u backup fix/headless-tests

# Commit .gitea/workflows/ci.yml to LibreSprite feature branch (alongside fix/headless-tests changes or in a follow-up ci/workflow branch)

# Later, once Gitea is running, point origin at your Gitea repo
git remote add origin http://<gitea-host>:3000/<user>/LibreSprite.git
git push -u origin master
git checkout fix/headless-tests
git push -u origin headless-tests

# pulling changes from gitea
git pull origin branch_name
# pulling changes from shared backup
git pull backup branch_name

```
