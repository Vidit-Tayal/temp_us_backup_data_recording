ddmmyyyy=$(date +%d%m%Y)
slack_alert_py="/home/vidit/libs/slack_alert/slackAlert.py"
webhook_url="https://hooks.slack.com/services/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"
log="/home/vidit/opra_raw_data/$ddmmyyyy/logDataRecording_$ddmmyyyy.txt"
pattern="SlackAlert"

ssh -J vidit@192.169.1.245 root@145.246.203.18 "tail -F '$log' | grep -F '$pattern'" |
while IFS= read -r line; do
    python3 $slack_alert_py $webhook_url $line
done