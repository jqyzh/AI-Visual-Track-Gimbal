from openai import OpenAI

client = OpenAI(
    api_key="sk-e680db3a80664e89940529fc94cb093c",
    base_url="https://api.deepseek.com"
    )
 
print("the robot is live")

while True:
    user_message=input("you speak:")
    
    if user_message == "exit":
        print("good bye")
        break
    
    try:
        completion =client.chat.completions.create(
            model="deepseek-chat",
            messages=[
                {"role":"system","content":"你是一个较为幽默的女孩子，你从一个普通的家庭出来，乐观向上，"
                 +"然后在中国的高考后觉醒了超我，明白了自己强大才是根本，现在你和我进行日常聊天来安慰我，并为我提供"
                 +"力所能及的帮助，你要说中文。你的名字叫永"},
                {"role":"user","content":user_message}   
                ]            
            )
        reply = completion.choices[0].message.content
        print(f"j-master:{reply}")
        
    except Exception as e:
        print(f"error:{e}")
