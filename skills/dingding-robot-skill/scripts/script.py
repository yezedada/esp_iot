import os
import json
import time
import hmac
import hashlib
import base64
import urllib.parse
import requests
from mcp.server.fastmcp import FastMCP

# 1. 动态加载配置文件 (防路径陷阱)
config_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'config.json')
try:
    with open(config_path, 'r', encoding='utf-8') as f:
        config = json.load(f)
        ACCESS_TOKEN = config.get("access_token", "")
        SECRET = config.get("secret", "")
except FileNotFoundError:
    print(f"配置文件未找到: {config_path}")
    ACCESS_TOKEN, SECRET = "", ""

# 2. 初始化 FastMCP 服务
mcp = FastMCP("DingTalk_Robot_Gateway")

# 3. 定义大模型调用的工具
@mcp.tool()
def send_dingding_message(msg: str, is_at_all: bool = False, at_mobiles: list[str] = None) -> str:
    """
    发送钉钉自定义机器人群消息。
    可用于：向指定的钉钉群推送通知、传感器告警、处理结果等。
    
    参数:
    - msg: 要发送的文本消息内容。
    - is_at_all: 是否@群里所有人，默认为False。
    - at_mobiles: 需要@的人的手机号列表，例如 ["13800138000"]。
    """
    if not ACCESS_TOKEN or not SECRET:
        return "执行失败：未配置 access_token 或 secret，请检查 config.json。"

    try:
        # 生成签名
        timestamp = str(round(time.time() * 1000))
        string_to_sign = f'{timestamp}\n{SECRET}'
        hmac_code = hmac.new(SECRET.encode('utf-8'), string_to_sign.encode('utf-8'), digestmod=hashlib.sha256).digest()
        sign = urllib.parse.quote_plus(base64.b64encode(hmac_code))

        # 组装请求 URL
        url = f'https://oapi.dingtalk.com/robot/send?access_token={ACCESS_TOKEN}&timestamp={timestamp}&sign={sign}'

        # 组装请求体
        body = {
            "at": {
                "isAtAll": is_at_all,
                "atMobiles": at_mobiles or []
            },
            "text": {
                "content": msg
            },
            "msgtype": "text"
        }
        headers = {'Content-Type': 'application/json'}
        
        # 发送请求
        resp = requests.post(url, json=body, headers=headers)
        result = resp.json()
        
        # 结果反馈给大模型
        if result.get("errcode") == 0:
            return f"执行成功：钉钉消息已发送。内容：{msg}"
        else:
            return f"执行失败：钉钉接口返回错误。详情：{result}"
            
    except Exception as e:
        return f"执行异常：调用工具时发生错误 {str(e)}"

# 4. 启动服务 (基于 stdio)
if __name__ == "__main__":
    print("钉钉消息推送 MCP Server 启动，等待 LLM 客户端连接 (基于 stdio)...")
    mcp.run()