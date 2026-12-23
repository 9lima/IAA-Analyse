

int main(int argc, char **argv)
{
    std::cout << "Intel(R) Query Processing Library version is " << qpl_get_library_version() << ".\n";
    qpl_path_t execution_path;
    if (parse_execution_path(argc, argv, &execution_path) != 0)
        return -1;
}