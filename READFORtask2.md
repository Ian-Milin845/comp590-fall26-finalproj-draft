After executing the playbook.yml (If you don't already have a local gitea user set up with it. The way it is set up you can't use the browser to register a new user)
```
sudo -u git env GITEA_WORK_DIR=/var/lib/gitea /usr/local/bin/gitea --config /etc/gitea/app.ini admin user create --admin --username <your_username> --password <your_password> --email <your_email@example.com>
```
