tag = require("tag")

db = tag.new_database()

print(db)

x = db:add_tag("dopey", "INT")

print(x)


