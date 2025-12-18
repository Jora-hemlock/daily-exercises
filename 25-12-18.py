import re  # 导入正则表达式模块
# exercise 1：变量与基本操作
# personal_info
print("---个人信息---")

name = input("输入你的名字：")
age = int(input("输入你的年龄："))
height = float(input("输入你的身高(单位m)："))
weight = float(input("输入你的体重(单位kg)："))
coding_experience = input("有没有学习过编程？学的哪一门：")
skills_want_to_learn = input("你想学习的技能有哪些？中间用，隔开：")
want_to_be = input("你想成为什么样的人？")

print("---计算相关信息---")
bmi = weight / height ** 2
print(f"BMI指数为: {bmi}")
the_age_after_3_years = age + 3
print(f"3年后的年龄为：{the_age_after_3_years}")
the_number_of_skills_want_to_learn = len(skills_want_to_learn.split('，'))
print(f"想学习的技能有：{the_number_of_skills_want_to_learn}个")

print("---自我介绍---")
print(f"你好，我叫{name}, 今年{age}岁，{coding_experience}，想要学习的技能：{skills_want_to_learn}, 我想成为{want_to_be}")

# exercise 2：字符串操作
print("---员工信息分析---")
department = input("请输入部门名称：")
print(f"部门名称：{department}")
current_year = int(input("请输入当前年份："))
print(f"当前年份：{current_year}")
birth_year = int(input("请输入出生年份："))
print(f"出生年份：{birth_year}")
monthly_salary = float(input("请输入月薪："))
print(f"月薪：{monthly_salary}")
start_work_year = int(input("请输入开始工作年份："))
year_salary = monthly_salary * 12
income_level = ""
if year_salary > 200000:
    income_level = "高收入"
elif 100000 < year_salary < 200000:
    income_level = "中等收入"
else:
    income_level = "低收入"
print(f"收入水平：{income_level}")
print(f"部门：{department}，年龄：{current_year-birth_year}，月薪：{monthly_salary}，年薪：{year_salary}，工作年限：{current_year-start_work_year}，收入水平：{income_level}")

# 字符串操作-简单的日志处理
# 1.定义原始日志
log = "2025-12-15 10:30:00 WARNING [127.0.0.1] 用户admin尝试获取失败，原因：密码错误，重试次数：3"
print("=" * 50)   # 打印50个*作为分隔符
print("---日志分析---")
print(f"原始日志：{log}")  # 格式化输出打印原始日志
print("-" * 50)  # 打印50个-作为分隔符
# 2.提取时间戳
timestamp = log[0:19]  # 提取时间戳，从0到19个字符，索引从0开始，不包含第19个字符
print(f"时间戳：{timestamp}")  # 打印时间戳
# 3.提取IP地址
# start_index = log.index("[") + 1  # 找到[的索引位置+1，即IP地址的开始位置，因为[是1个字符
# end_index = log.index("]")  # 找到]的索引位置，即IP地址的结束位置
ip_address = log[log.index("[") + 1:log.index("]")]             # ip地址=[]里面的内容
print(f"IP地址：{ip_address}")   # 打印IP地址
# 4.提取用户名
user_name = log[log.index("用户") + 2:log.index("尝试")]  # 从用户后面的第一个字符开始，到尝试前面的最后一个字符结束。+2是因为用户这个两个字占2个字符
# 5.重试次数
# 其实这里错了，因为这个重复的次数可能不止一次
# retry_times = log[log.index("重试次数：") + 5]  # 从重试次数：后面的第一个字符开始，到最后一个字符结束。+5是因为重试次数：这个字符串占5个字符
# 新思路： 用正则表达式提取重试次数
numbers = re.findall(r'\d+', log)  # 找到所有数字，\d+匹配一个或多个连续的数字，因为正则表达式是贪婪匹配，会尽可能匹配多个字符。
# print(f"日志中所有数字：{numbers}")
# if numbers:
retry_times = int(numbers[-1])  # 取最后一个数字，因为重试次数可能有多个，比如5，10，100

retry_times = int(retry_times)  # 将字符串转换为整数，因为log[index]只取索引位置的第一个字符，所以需要循环提取，毕竟重试次数可能有多个，比如5，10，100
print(f"重试次数：{retry_times}")
# 6.判断安全级别
security_level = ""
if retry_times > 2 and "密码错误" in log:
    security_level = "高危"
elif retry_times > 2 or "密码错误" in log:
    security_level = "低危"
else:
    security_level = "安全"  # 如果没有重试次数和密码错误，则为安全级别，即一次就输入了正确密码，安全
    print(f"安全级别：{security_level}")

# 7.打印日志分析结果
print(f"---日志分析结果---"
      f"时间戳：{timestamp} "
      f"IP地址：{ip_address} "
      f"用户名：{user_name} "
      f"重试次数：{retry_times} "
      f"安全级别：{security_level}")

# 8.创建日志字典  # 字典由键值对组成，键值对之间用逗号分隔，每个键值对之间用冒号分隔。
log_dict = {
    "时间戳": timestamp,
    "IP地址": ip_address,
    "用户名": user_name,
    "重试次数": retry_times,
    "安全级别": security_level
}

