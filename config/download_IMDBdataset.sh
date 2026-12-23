# Create dataset directory
mkdir -p ../imdb_dataset
cd ../imdb_dataset

# Download all seven datasets
wget https://datasets.imdbws.com/name.basics.tsv.gz
wget https://datasets.imdbws.com/title.basics.tsv.gz
wget https://datasets.imdbws.com/title.principals.tsv.gz

# Extract all files
gunzip *.tsv.gz
rm *.gz
# List extracted files and sizes
ls -lh *.tsv