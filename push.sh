#!/bin/bash
GIT_SSH_COMMAND="ssh -i ~/.ssh/nrbn.pub" git add .
GIT_SSH_COMMAND="ssh -i ~/.ssh/nrbn.pub" git commit -m 'message'
GIT_SSH_COMMAND="ssh -i ~/.ssh/nrbn.pub" git push origin develop
