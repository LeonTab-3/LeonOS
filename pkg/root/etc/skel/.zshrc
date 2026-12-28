# zsh, die Standard-Shell von macOS
PROMPT='%F{cyan}%1~%f %B%#%b '
HISTFILE=~/.zsh_history
HISTSIZE=50000
SAVEHIST=50000
setopt SHARE_HISTORY HIST_IGNORE_DUPS
autoload -Uz compinit && compinit
bindkey -e

# Befehle, die Mac-Nutzer erwarten
alias open='xdg-open'
alias pbcopy='wl-copy'
alias pbpaste='wl-paste'

for plugin in zsh-autosuggestions zsh-syntax-highlighting; do
  [ -r /usr/share/$plugin/$plugin.zsh ] && . /usr/share/$plugin/$plugin.zsh
done
