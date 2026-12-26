cd /home/claude; timeout 400 python3 -u -I project/tools/vm370/cms.py -t 240 "$@" 2>&1 < /dev/null | grep -v '^$' | cut -c1-100
